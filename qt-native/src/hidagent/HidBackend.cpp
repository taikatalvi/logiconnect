#include "HidBackend.h"
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <algorithm>
#include <cmath>

using namespace hid;

namespace {

constexpr int kScaleMin = 32, kScaleDefault = 256, kScaleMax = 768;   // 0x2205 range

QString cidKey(uint16_t cid) { return QStringLiteral("0x") + QStringLiteral("%1").arg(cid, 4, 16, QLatin1Char('0')).toUpper(); }

uint16_t parseCid(const QString &s) {
    bool ok = false;
    const uint v = s.toUInt(&ok, 0);
    return ok ? uint16_t(v) : 0;
}

int devioDeviceType(int kind) {
    switch (kind) {
    case 0: return 1;   // Keyboard
    case 1: return 7;   // RemoteControl
    case 2: return 3;   // Numpad
    case 3: return 2;   // Mouse
    case 4: return 9;   // Touchpad
    case 5: return 8;   // Trackball
    case 6: return 4;   // Presenter
    default: return 6;  // Unknown
    }
}

// UI pointer speed 0..10 <-> 0x2205 scaling value (geometric around the default)
int scaleFromUi(int ui) {
    const double s = (std::max(0, std::min(10, ui)) - 5) / 5.0;
    return hidpp::pointerSpeedValue(s, kScaleMin, kScaleDefault, kScaleMax);
}
int uiFromScale(int v) {
    if (v <= 0) return 5;
    const double end = v >= kScaleDefault ? kScaleMax : kScaleMin;
    const double a = std::log(double(v) / kScaleDefault) / std::log(end / kScaleDefault);
    const double s = v >= kScaleDefault ? a : -a;
    return int(std::lround(5 + 5 * s));
}

// 0x1982 levels are a raw byte whose range the notes do not decode; the UI range is an
// assumption (0..100, the scale 0x1981 reports) and the device may clamp or reject larger values.
constexpr int kBacklightUiMax = 100;

QJsonObject backlightJson(const BacklightState &b) {
    QJsonObject o{{"enabled", b.enabled}};
    if (b.status >= 0) o["status"] = QString::fromLatin1(hidpp::backlightStatusName(b.status));
    if (b.feature == 0x1982) {
        const bool manual = b.mode == 3 || b.mode == 4;
        o["level"] = manual ? b.manualLevel : std::max(0, b.level);
        o["max"] = kBacklightUiMax;
        o["mode"] = b.mode;
        o["modeName"] = QString::fromLatin1(hidpp::backlightModeName(b.mode));
        o["powerSave"] = b.powerSave;
        if (b.effect >= 0) {
            o["effect"] = b.effect;
            o["effectName"] = QString::fromLatin1(hidpp::backlightEffectName(b.effect));
        }
    } else {
        // 0x1983 has no level setter: the level is read-only, so no "max" (no slider)
        if (b.level >= 0) o["level"] = b.level;
        o["duration"] = b.duration;
        o["handDetection"] = b.handDetection;
    }
    return o;
}

bool controlListed(const Control &c) {
    if (c.cid == 0x0050 || c.cid == 0x0051) return false;   // keep left/right click safe
    return c.divertable() || c.reprogrammable();
}

} // namespace

HidBackend::HidBackend(bool simulate, const QString &settingsPath, QObject *parent)
    : QObject(parent), m_simulate(simulate), m_settingsPath(settingsPath) {
    connect(&m_rescan, &QTimer::timeout, this, &HidBackend::rescan);
    connect(&m_battery, &QTimer::timeout, this, [this] {
        for (auto &kv : m_entries)
            if (kv.second->online) refresh(*kv.second);
    });
}

HidBackend::~HidBackend() = default;

void HidBackend::start() {
    loadSettings();
    std::string err;
    m_input.reset(createInputSink(&err));
    if (!err.empty())
        qWarning().noquote() << "[hid] input emulation:" << QString::fromStdString(err)
                             << (m_input ? "" : "- button actions are logged only");

    if (m_simulate) {
        auto sim = std::make_unique<SimMouse>();
        m_sim = sim.get();
        HidDeviceInfo info;
        info.key = "sim";
        info.bus = 0x0005;
        info.vendor = kLogitechVendor;
        info.product = 0xB037;
        info.name = "Simulated MX Anywhere 3S";
        info.reports.longReport = true;
        openNode(info, std::move(sim), QStringLiteral("sim"));

        auto kb = std::make_unique<SimKeyboard>();
        m_simKb = kb.get();
        HidDeviceInfo kbInfo = info;
        kbInfo.key = "sim-kb";
        kbInfo.product = 0xB378;
        kbInfo.name = "Simulated MX Keys S";
        openNode(kbInfo, std::move(kb), QStringLiteral("sim-kb"));
    } else {
        qInfo().noquote() << "[hid] discovery:" << discoveryBackend();
        rescan();
        m_rescan.start(3000);
    }
    m_battery.start(5 * 60 * 1000);
}

// ------------------------------------------------------------------ discovery

void HidBackend::rescan() {
    const auto found = enumerateDevices();
    std::set<QString> present;
    for (const HidDeviceInfo &n : found) {
        if (n.skip) continue;                    // reached through the receiver node
        const QString key = QString::fromStdString(n.key);
        present.insert(key);
        if (m_nodes.count(key)) continue;
        std::string err;
        auto io = openDevice(n, &err);
        if (!io) {
            static std::set<QString> warned;
            if (warned.insert(key).second)
                qWarning().noquote() << "[hid] cannot open" << key << QString::fromStdString(err)
                                     << "- see README (udev rule / Input Monitoring)";
            continue;
        }
        openNode(n, std::move(io), key);
    }
    std::vector<QString> gone;
    for (const auto &kv : m_nodes)
        if (!kv.first.startsWith(QLatin1String("sim")) && (!present.count(kv.first) || !kv.second.node->alive()))
            gone.push_back(kv.first);
    for (const QString &k : gone) closeNode(k);
}

void HidBackend::openNode(const HidDeviceInfo &info, std::unique_ptr<HidIo> io, const QString &key) {
    Node n;
    n.key = key;
    n.info = info;
    n.node = std::make_shared<HidppNode>(std::move(io), info.reports.shortReport,
                                         info.reports.longReport);
    const int fd = n.node->fd();
    if (fd >= 0) {
        n.notifier = std::make_unique<QSocketNotifier>(fd, QSocketNotifier::Read);
        connect(n.notifier.get(), &QSocketNotifier::activated, this, [this, key] { pumpNode(key); });
    } else {
        n.poller = std::make_unique<QTimer>();
        connect(n.poller.get(), &QTimer::timeout, this, [this, key] { pumpNode(key); });
        n.poller->start(20);
    }
    qInfo().noquote() << "[hid] node" << key << QString::fromStdString(info.name)
                      << QStringLiteral("%1:%2").arg(info.vendor, 4, 16, QLatin1Char('0')).arg(info.product, 4, 16, QLatin1Char('0'))
                      << (n.info.receiver ? "receiver" : "direct");
    Node &stored = m_nodes[key] = std::move(n);

    if (stored.info.receiver) {
        // wireless notifications + "software present" so the receiver reports (dis)connects;
        // read first and only add these bits, other software may rely on the rest
        Bytes flags{0x00, 0x00, 0x00};
        const Reply cur = stored.node->registerAccess(0xFF, 0x81, 0x00, {});
        if (cur.ok() && cur.params.size() >= 3) flags.assign(cur.params.begin(), cur.params.begin() + 3);
        flags[1] |= 0x09;
        stored.node->registerAccess(0xFF, 0x80, 0x00, flags);
        for (uint8_t i = 1; i <= 6; ++i) probeIndex(stored, i);
    } else {
        probeIndex(stored, kDirectIndex);
    }
    pumpNode(key);
}

void HidBackend::closeNode(const QString &key) {
    for (auto &kv : m_entries)
        if (kv.second->nodeKey == key) {
            setOffline(*kv.second);
            kv.second->dev.reset();   // drops the last reference to the node and its fd
        }
    auto it = m_nodes.find(key);
    if (it == m_nodes.end()) return;
    // this may run inside the node's own notifier/timer callback: delete those later
    if (it->second.notifier) {
        it->second.notifier->setEnabled(false);
        it->second.notifier.release()->deleteLater();
    }
    if (it->second.poller) {
        it->second.poller->stop();
        it->second.poller.release()->deleteLater();
    }
    m_nodes.erase(it);
    qInfo().noquote() << "[hid] node gone" << key;
}

void HidBackend::probeIndex(Node &n, uint8_t index) {
    const QString key = n.key;
    auto dev = std::make_unique<HidppDevice>(n.node, index);
    if (dev->ping() && dev->init()) attach(n, std::move(dev));
    schedulePump(key);
}

void HidBackend::schedulePump(const QString &key) {
    auto it = m_nodes.find(key);
    if (it == m_nodes.end() || !it->second.node->hasPending()) return;
    QTimer::singleShot(0, this, [this, key] { pumpNode(key); });
}

bool HidBackend::kernelManagesHiRes(const Entry &e) const {
    auto it = m_nodes.find(e.nodeKey);
    return it != m_nodes.end() && it->second.info.kernelManagesHiRes;
}

void HidBackend::releaseHeld(Entry &e) {
    const std::set<uint16_t> held = e.pressed;
    e.pressed.clear();
    e.gestureMotion.clear();   // an interrupted gesture does nothing
    for (uint16_t c : held) runAction(e, c, false);
}

void HidBackend::attach(Node &n, std::unique_ptr<HidppDevice> dev) {
    QString id = dev->unitId.empty()
                     ? QStringLiteral("hidpp-%1-%2").arg(QString::number(qHash(n.key), 16)).arg(dev->index())
                     : QStringLiteral("hidpp-%1").arg(QString::fromStdString(dev->unitId).toLower());
    auto &slot = m_entries[id];
    if (!slot) slot = std::make_unique<Entry>();
    Entry &e = *slot;
    e.id = id;
    e.nodeKey = n.key;
    e.index = dev->index();
    releaseHeld(e);
    e.dev = std::move(dev);
    e.online = true;
    qInfo().noquote() << "[hid] device" << id << QString::fromStdString(e.dev->name)
                      << "on" << n.key << "index" << e.index;
    applySaved(e);
    refresh(e);
}

void HidBackend::setOffline(Entry &e) {
    if (!e.online) return;
    releaseHeld(e);
    e.online = false;
    e.state["online"] = false;
    qInfo().noquote() << "[hid] device offline" << e.id;
    emit deviceChanged(e.state);
}

HidBackend::Entry *HidBackend::entryFor(const QString &nodeKey, uint8_t index) {
    for (auto &kv : m_entries)
        if (kv.second->nodeKey == nodeKey && kv.second->index == index) return kv.second.get();
    return nullptr;
}

// ------------------------------------------------------------------ events

void HidBackend::pumpNode(const QString &key) {
    if (m_pumping) return;
    m_pumping = true;
    for (int round = 0; round < 64; ++round) {   // until drained (bounded against floods)
        auto it = m_nodes.find(key);
        if (it == m_nodes.end()) break;
        std::deque<Bytes> events = it->second.node->drainEvents();
        if (!it->second.node->alive()) {
            m_pumping = false;
            closeNode(key);
            return;
        }
        if (events.empty()) break;
        for (const Bytes &r : events) {
            if (r.size() < 4) continue;
            Entry *e = entryFor(key, r[1]);
            if (r[2] == 0x41 && r.size() >= 5) {           // receiver: device (dis)connected
                const bool up = (r[4] & 0x40) == 0;
                const uint8_t index = r[1];
                if (up) {
                    // give the device a moment to finish connecting, then re-init
                    QTimer::singleShot(600, this, [this, key, index] {
                        auto nit = m_nodes.find(key);
                        if (nit != m_nodes.end()) probeIndex(nit->second, index);
                    });
                } else if (e) {
                    setOffline(*e);
                }
                continue;
            }
            if (e && e->online) handleEvent(*e, decodeEvent(*e->dev, r));
        }
    }
    m_pumping = false;
}

void HidBackend::handleEvent(Entry &e, const DeviceEvent &ev) {
    switch (ev.kind) {
    case DeviceEvent::Battery: {
        QJsonObject bat{{"percentage", ev.battery.percent},
                        {"charging", ev.battery.charging == 1},
                        {"level", ev.battery.level}};
        e.state["battery"] = bat;
        emit deviceChanged(e.state);
        break;
    }
    case DeviceEvent::DivertedButtons: {
        const std::set<uint16_t> now(ev.pressed.begin(), ev.pressed.end());
        for (uint16_t c : now)
            if (!e.pressed.count(c)) runAction(e, c, true);
        for (uint16_t c : e.pressed)
            if (!now.count(c)) runAction(e, c, false);
        e.pressed = now;
        break;
    }
    case DeviceEvent::WheelSwitch:
        refresh(e);
        break;
    case DeviceEvent::RawXY:
        for (auto &kv : e.gestureMotion) {
            kv.second.first += ev.dx;
            kv.second.second += ev.dy;
        }
        break;
    case DeviceEvent::Reconfigure:
        qInfo().noquote() << "[hid]" << e.id << "reconnected, re-applying settings";
        applySaved(e);
        refresh(e);
        break;
    case DeviceEvent::Backlight: {
        // backlight keys or the ambient light sensor changed the current level
        QJsonObject bl = e.state.value("backlight").toObject();
        if (bl.isEmpty()) break;
        bl["level"] = ev.level;
        bl["status"] = QString::fromLatin1(hidpp::backlightStatusName(ev.status));
        e.state["backlight"] = bl;
        emit deviceChanged(e.state);
        break;
    }
    case DeviceEvent::FnInversion:
        if (!e.state.contains("fnInverted")) break;
        e.state["fnInverted"] = ev.fnInverted;
        emit deviceChanged(e.state);
        break;
    default:
        break;
    }
}

void HidBackend::runAction(Entry &e, uint16_t cid, bool down) {
    const QString name = assignedAction(e, cid);
    qInfo().noquote() << "[hid]" << e.id << cidKey(cid) << (down ? "down" : "up") << "->" << name;
    if (name == QLatin1String(kActionGestures)) {
        if (down) {
            e.gestureMotion[cid] = {0, 0};
            return;
        }
        const auto it = e.gestureMotion.find(cid);
        if (it == e.gestureMotion.end()) return;
        const std::pair<int, int> m = it->second;
        e.gestureMotion.erase(it);
        const GestureDirection dir = classifyGesture(m.first, m.second);
        const QString act = gestureAction(e, cid, dir);
        qInfo().noquote() << "[hid]" << e.id << "gesture" << gestureDirectionName(dir)
                          << QStringLiteral("(%1, %2)").arg(m.first).arg(m.second) << "->" << act;
        performOnce(e, act);
        return;
    }
    if (name == QLatin1String(kActionSmartShift)) {
        if (!down) return;
        if (auto s = e.dev->smartShift()) {
            e.dev->setSmartShift(!s->ratchet, 0, 0);
            refresh(e);
        }
        return;
    }
    const ActionDef *a = findAction(name.toStdString());
    if (!a || !m_input) return;
    const std::vector<int> &keys = platformKeys(*a);
    if (!keys.empty()) m_input->send(keys, down);
}

// ------------------------------------------------------------------ state

QString HidBackend::assignedAction(const Entry &e, uint16_t cid) const {
    const QJsonObject btns = savedFor(e.id).value("buttons").toObject();
    return btns.value(cidKey(cid)).toString(QLatin1String(kActionDefault));
}

QString HidBackend::gestureAction(const Entry &e, uint16_t cid, GestureDirection dir) const {
    const QJsonObject g = savedFor(e.id).value("gestures").toObject().value(cidKey(cid)).toObject();
    return g.value(QLatin1String(gestureDirectionName(dir)))
        .toString(QLatin1String(defaultGestureAction(dir)));
}

void HidBackend::performOnce(Entry &e, const QString &name) {
    if (name == QLatin1String(kActionSmartShift)) {
        if (auto s = e.dev->smartShift()) {
            e.dev->setSmartShift(!s->ratchet, 0, 0);
            refresh(e);
        }
        return;
    }
    const ActionDef *a = findAction(name.toStdString());
    if (!a || !m_input) return;
    const std::vector<int> &keys = platformKeys(*a);
    if (keys.empty()) return;
    m_input->send(keys, true);
    m_input->send(keys, false);
}

void HidBackend::refresh(Entry &e) {
    if (!e.dev) return;
    HidppDevice &d = *e.dev;
    // a device behind a receiver can be asleep or out of range: do not publish a
    // half-empty state as online, and do not wait on every feature
    if (!d.ping()) {
        setOffline(e);
        return;
    }
    auto nodeIt = m_nodes.find(e.nodeKey);
    QJsonObject s;
    s["id"] = e.id;
    s["name"] = QString::fromStdString(d.name.empty() ? "Logitech device" : d.name);
    const char *kind = deviceKindName(d.kind);
    const bool pointer = d.kind == 3 || d.kind == 4 || d.kind == 5;
    s["type"] = pointer ? QStringLiteral("mouse") : QString::fromLatin1(kind);
    s["deviceType"] = devioDeviceType(d.kind);
    s["online"] = e.online;
    s["unitId"] = QString::fromStdString(d.unitId);
    s["modelId"] = QString::fromStdString(d.modelId);
    s["protocol"] = QStringLiteral("%1.%2").arg(d.protocolMajor).arg(d.protocolMinor);
    if (nodeIt != m_nodes.end()) {
        const Node &n = nodeIt->second;
        if (n.info.receiver) {
            s["busType"] = 1;
            s["connection"] = QStringLiteral("receiver");
            const uint16_t p = n.info.product;
            if (p == 0xC548) s["protocolType"] = 16;                       // Bolt (BLE Pro)
            else if (p == 0xC52B || p == 0xC532) s["protocolType"] = 11;   // Unifying
            else if (p >= 0xC539) s["protocolType"] = 12;                  // Lightspeed
        } else if (n.info.bus == 0x0005) {
            s["busType"] = 3;
            s["connection"] = QStringLiteral("bluetooth");
        } else {
            s["busType"] = 0;
            s["connection"] = QStringLiteral("usb");
        }
    }

    if (auto b = d.battery())
        s["battery"] = QJsonObject{{"percentage", b->percent}, {"charging", b->charging == 1},
                                   {"level", b->level}};
    if (auto p = d.dpi()) {
        QJsonArray levels;
        for (int l : p->levels) levels.append(l);
        s["dpi"] = QJsonObject{{"min", p->min}, {"max", p->max}, {"step", p->step},
                               {"current", p->current}, {"default", p->def}, {"levels", levels}};
    }
    if (auto v = d.pointerScaling()) s["pointerSpeed"] = uiFromScale(*v);
    if (auto w = d.smartShift()) {
        const bool smart = w->threshold > 0 && w->threshold < 0xFF;
        QJsonObject o{{"mode", w->ratchet ? "ratchet" : "freespin"},
                      {"smartShift", smart},
                      {"sensitivity", smart ? w->threshold : savedFor(e.id).value("wheel").toObject().value("sensitivity").toInt(10)},
                      {"tunable", w->tunable}};
        if (w->tunable) {
            o["torque"] = w->torque;
            o["maxTorque"] = 100;
        }
        s["wheel"] = o;
    }
    if (auto w = d.wheel())
        s["scroll"] = kernelManagesHiRes(e)
            ? QJsonObject{{"inverted", w->inverted}, {"multiplier", w->multiplier}}
            : QJsonObject{{"hiRes", w->hiRes}, {"inverted", w->inverted},
                                  {"multiplier", w->multiplier}};
    if (auto h = d.hosts())
        s["hosts"] = QJsonObject{{"count", h->count}, {"current", h->current}};
    if (auto b = d.backlight()) s["backlight"] = backlightJson(*b);
    if (auto f = d.fnInversion()) {
        s["fnInverted"] = f->inverted;
        if (f->defaultState >= 0) s["fnInvertedDefault"] = f->defaultState != 0;
    }

    QJsonArray buttons;
    const QString unnamed = pointer ? QStringLiteral("Button %1") : QStringLiteral("Key %1");
    for (const Control &c : d.controls()) {
        if (!controlListed(c)) continue;
        const char *label = controlName(c.cid);
        QJsonObject b{{"id", cidKey(c.cid)},
                      {"label", label ? QString::fromLatin1(label) : unnamed.arg(cidKey(c.cid))},
                      {"action", assignedAction(e, c.cid)}};
        if (c.divertable() && c.rawXy()) {
            b["gestureCapable"] = true;
            QJsonObject g;
            for (GestureDirection dir : {GestureDirection::Click, GestureDirection::Up, GestureDirection::Down,
                                         GestureDirection::Left, GestureDirection::Right})
                g[QLatin1String(gestureDirectionName(dir))] = gestureAction(e, c.cid, dir);
            b["gestures"] = g;
        }
        buttons.append(b);
    }
    s["buttons"] = buttons;
    QJsonArray actions, gestureActions;
    for (const ActionDef &a : actionTable()) {
        const QString n = QString::fromLatin1(a.name);
        actions.append(n);
        if (n != QLatin1String(kActionDefault) && n != QLatin1String(kActionGestures)) gestureActions.append(n);
    }
    s["actions"] = actions;
    s["gestureActions"] = gestureActions;

    e.state = s;
    emit deviceChanged(e.state);
    schedulePump(e.nodeKey);
}

QJsonArray HidBackend::devices() const {
    QJsonArray out;
    for (const auto &kv : m_entries) out.append(kv.second->state);
    return out;
}

QJsonObject HidBackend::device(const QString &id) const {
    auto it = m_entries.find(id);
    return it == m_entries.end() ? QJsonObject{} : it->second->state;
}

// ------------------------------------------------------------------ writes

QJsonObject HidBackend::apply(const QString &id, const QJsonObject &patch) {
    auto it = m_entries.find(id);
    if (it == m_entries.end()) return {};
    Entry &e = *it->second;
    if (!e.online) return e.state;
    applyPatch(e, patch);
    refresh(e);
    pumpNode(e.nodeKey);
    return e.state;
}

bool HidBackend::applyPatch(Entry &e, const QJsonObject &p) {
    HidppDevice &d = *e.dev;
    bool ok = true;
    if (p.contains("dpi")) {
        const int v = p.value("dpi").toObject().value("current").toInt();
        if (v > 0) {
            ok &= d.setDpi(v);
            storeSetting(e.id, "dpi", v);
        }
    }
    if (p.contains("pointerSpeed") && d.has(0x2205)) {
        const int ui = p.value("pointerSpeed").toInt();
        ok &= d.setPointerScaling(scaleFromUi(ui));
        storeSetting(e.id, "pointerSpeed", ui);
    }
    if (p.contains("wheel")) {
        auto cur = d.smartShift();
        if (cur) {
            QJsonObject w = savedFor(e.id).value("wheel").toObject();
            const QJsonObject in = p.value("wheel").toObject();
            for (auto k = in.begin(); k != in.end(); ++k) w[k.key()] = k.value();
            const bool ratchet = w.value("mode").toString(cur->ratchet ? "ratchet" : "freespin") == "ratchet";
            const bool smart = w.value("smartShift").toBool(cur->threshold > 0 && cur->threshold < 0xFF);
            const int sens = std::max(1, std::min(50, w.value("sensitivity").toInt(cur->threshold ? cur->threshold : 10)));
            const int torque = w.value("torque").toInt(cur->torque);
            ok &= d.setSmartShift(ratchet, smart ? sens : 0xFF, torque);
            storeSetting(e.id, "wheel", w);
        }
    }
    if (p.contains("scroll")) {
        auto cur = d.wheel();
        if (cur) {
            const QJsonObject in = p.value("scroll").toObject();
            const bool hiRes = kernelManagesHiRes(e) ? cur->hiRes : in.value("hiRes").toBool(cur->hiRes);
            const bool inv = in.value("inverted").toBool(cur->inverted);
            ok &= d.setWheel(hiRes, inv);
            storeSetting(e.id, "scroll", QJsonObject{{"hiRes", hiRes}, {"inverted", inv}});
        }
    }
    if (p.contains("backlight")) {
        if (auto cur = d.backlight()) {
            const QJsonObject in = p.value("backlight").toObject();
            QJsonObject saved = savedFor(e.id).value("backlight").toObject();
            for (auto k = in.begin(); k != in.end(); ++k) saved[k.key()] = k.value();
            if (cur->feature == 0x1982 && (in.contains("level") || in.contains("mode"))) {
                // a level only applies in the manual modes (3 PermanentManual, 4 BasicManual)
                int mode = in.value("mode").toInt(-1);
                if (mode < 0 && in.contains("level"))
                    mode = (cur->mode == 3 || cur->mode == 4) ? cur->mode : 3;
                const int level = in.contains("level") ? std::max(0, std::min(255, in.value("level").toInt())) : -1;
                ok &= d.setBacklightLevel(mode, level);
                if (mode >= 0) saved["mode"] = mode;
            }
            if (cur->feature == 0x1982 && in.contains("powerSave"))
                ok &= d.setBacklightPowerSave(in.value("powerSave").toBool());
            if (cur->feature == 0x1982 && in.contains("effect"))
                ok &= d.setBacklightEffect(in.value("effect").toInt());
            if (cur->feature == 0x1983 && in.contains("duration"))
                ok &= d.setBacklightDuration(in.value("duration").toInt());
            if (cur->feature == 0x1983 && in.contains("handDetection"))
                ok &= d.setBacklightHandDetection(in.value("handDetection").toBool());
            if (in.contains("enabled")) ok &= d.setBacklightEnabled(in.value("enabled").toBool());
            saved.remove("status");
            saved.remove("max");
            storeSetting(e.id, "backlight", saved);
        }
    }
    if (p.contains("fnInverted") && d.fnInversion()) {
        const bool on = p.value("fnInverted").toBool();
        ok &= d.setFnInversion(on);
        storeSetting(e.id, "fnInverted", on);
    }
    if (p.contains("hosts")) {
        const int h = p.value("hosts").toObject().value("current").toInt(-1);
        if (h >= 0) ok &= d.setHost(h);
    }
    if (p.contains("setButton")) {
        const QJsonObject sb = p.value("setButton").toObject();
        const uint16_t cid = parseCid(sb.value("id").toString());
        const QString action = sb.value("action").toString();
        if (cid && assignButton(e, cid, action)) {
            QJsonObject saved = savedFor(e.id);
            QJsonObject btns = saved.value("buttons").toObject();
            if (action == QLatin1String(kActionDefault)) btns.remove(cidKey(cid));
            else btns[cidKey(cid)] = action;
            storeSetting(e.id, "buttons", btns);
        } else {
            ok = false;
        }
    }
    if (p.contains("setGesture")) {
        // {"id": "0x00C3", "direction": "up", "action": "Volume Up"}
        const QJsonObject sg = p.value("setGesture").toObject();
        const uint16_t cid = parseCid(sg.value("id").toString());
        const QString dir = sg.value("direction").toString();
        const QString action = sg.value("action").toString();
        static const QStringList dirs{"click", "up", "down", "left", "right"};
        if (cid && dirs.contains(dir) && findAction(action.toStdString()) &&
            action != QLatin1String(kActionGestures) && action != QLatin1String(kActionDefault)) {
            QJsonObject all = savedFor(e.id).value("gestures").toObject();
            QJsonObject g = all.value(cidKey(cid)).toObject();
            g[dir] = action;
            all[cidKey(cid)] = g;
            storeSetting(e.id, "gestures", all);
        } else {
            ok = false;
        }
    }
    if (!ok) qWarning().noquote() << "[hid]" << e.id << "some settings were not applied";
    return ok;
}

bool HidBackend::assignButton(Entry &e, uint16_t cid, const QString &action) {
    HidppDevice &d = *e.dev;
    const auto ctrls = d.controls();
    const Control *src = nullptr;
    for (const Control &c : ctrls)
        if (c.cid == cid) src = &c;
    if (!src) return false;
    const ActionDef *a = findAction(action.toStdString());
    if (!a) return false;

    hidpp::ReportingArgs args;
    args.cid = cid;
    args.rawXyCapable = src->rawXy();

    // gestures: divert with raw XY so the device reports movement while the control is held
    if (action == QLatin1String(kActionGestures)) {
        if (!src->divertable() || !src->rawXy()) return false;
        args.rawXy = true;
        return d.setReporting(hidpp::ReportingOp::Divert, args);
    }

    // the control's own function, or SmartShift toggle on the wheel-mode button
    if (action == QLatin1String(kActionDefault) || a->nativeCid == cid)
        return d.setReporting(hidpp::ReportingOp::Undivert, args);

    // native remap when the target is in the source's group mask
    if (a->nativeCid) {
        for (const Control &t : ctrls) {
            if (t.cid != a->nativeCid || t.group == 0) continue;
            if (src->gmask & (1 << (t.group - 1))) {
                args.target = t.cid;
                return d.setReporting(hidpp::ReportingOp::Remap, args);
            }
        }
    }
    if (!src->divertable()) return false;
    return d.setReporting(hidpp::ReportingOp::Divert, args);
}

void HidBackend::applySaved(Entry &e) {
    const QJsonObject s = savedFor(e.id);
    if (s.isEmpty()) return;
    QJsonObject patch;
    if (s.contains("dpi")) patch["dpi"] = QJsonObject{{"current", s.value("dpi")}};
    if (s.contains("pointerSpeed")) patch["pointerSpeed"] = s.value("pointerSpeed");
    if (s.contains("wheel")) patch["wheel"] = s.value("wheel");
    if (s.contains("scroll")) patch["scroll"] = s.value("scroll");
    if (s.contains("backlight")) patch["backlight"] = s.value("backlight");
    if (s.contains("fnInverted")) patch["fnInverted"] = s.value("fnInverted");
    applyPatch(e, patch);
    const QJsonObject btns = s.value("buttons").toObject();
    for (auto it = btns.begin(); it != btns.end(); ++it)
        assignButton(e, parseCid(it.key()), it.value().toString());
    qInfo().noquote() << "[hid]" << e.id << "saved settings re-applied";
}

// ------------------------------------------------------------------ persistence

void HidBackend::loadSettings() {
    QFile f(m_settingsPath);
    if (f.open(QIODevice::ReadOnly)) m_settings = QJsonDocument::fromJson(f.readAll()).object();
}

void HidBackend::saveSettings() {
    QDir().mkpath(QFileInfo(m_settingsPath).absolutePath());
    QSaveFile f(m_settingsPath);
    if (!f.open(QIODevice::WriteOnly)) return;
    f.write(QJsonDocument(m_settings).toJson(QJsonDocument::Indented));
    f.commit();
}

QJsonObject HidBackend::savedFor(const QString &id) const {
    return m_settings.value(id).toObject();
}

void HidBackend::storeSetting(const QString &id, const QString &key, const QJsonValue &value) {
    QJsonObject s = savedFor(id);
    s[key] = value;
    m_settings[id] = s;
    saveSettings();
}
