#include "Hidpp.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace hid {

using Clock = std::chrono::steady_clock;

HidppNode::HidppNode(std::unique_ptr<HidIo> io, bool hasShort, bool hasLong)
    : m_io(std::move(io)), m_short(hasShort), m_long(hasLong) {}

uint8_t HidppNode::nextSwid() {
    // 0x01 is used by the Linux kernel driver; keep to 0x0B..0x0F.
    m_swid = m_swid >= 0x0F ? 0x0B : uint8_t(m_swid + 1);
    return m_swid;
}

Reply HidppNode::request(uint8_t devIndex, uint8_t featIndex, uint8_t function,
                         const Bytes &params, int timeoutMs) {
    if (!m_alive) return Reply{ErrIo, {}};
    const uint8_t fnSwid = uint8_t((function << 4) | nextSwid());
    const bool useLong = m_long && (params.size() > 3 || !m_short);
    Bytes pkt(useLong ? 20 : 7, 0);
    pkt[0] = useLong ? 0x11 : 0x10;
    pkt[1] = devIndex;
    pkt[2] = featIndex;
    pkt[3] = fnSwid;
    for (size_t i = 0; i < params.size() && 4 + i < pkt.size(); ++i) pkt[4 + i] = params[i];
    if (!m_io->write(pkt)) return Reply{ErrIo, {}};   // a failed read marks the node dead
    return waitFor(devIndex, featIndex, fnSwid, false, timeoutMs);
}

Reply HidppNode::registerAccess(uint8_t devIndex, uint8_t subId, uint8_t reg,
                                const Bytes &params, int timeoutMs) {
    if (!m_alive) return Reply{ErrIo, {}};
    if (subId != 0x82 && !m_short) return Reply{ErrIo, {}};   // no short report on this node
    // only "set long register" (0x82) needs a 20-byte request
    Bytes pkt(subId == 0x82 ? 20 : 7, 0);
    pkt[0] = pkt.size() == 20 ? 0x11 : 0x10;
    pkt[1] = devIndex;
    pkt[2] = subId;
    pkt[3] = reg;
    for (size_t i = 0; i < params.size() && 4 + i < pkt.size(); ++i) pkt[4 + i] = params[i];
    if (!m_io->write(pkt)) return Reply{ErrIo, {}};   // a failed read marks the node dead
    return waitFor(devIndex, subId, reg, true, timeoutMs);
}

Reply HidppNode::waitFor(uint8_t devIndex, uint8_t b2, uint8_t b3, bool hidpp10, int timeoutMs) {
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
    Bytes r;
    for (;;) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                              deadline - Clock::now()).count();
        if (left <= 0) return Reply{ErrTimeout, {}};
        const int got = m_io->read(r, int(left));
        if (got < 0) {
            m_alive = false;
            return Reply{ErrIo, {}};
        }
        if (got == 0 || r.size() < 4) continue;
        if (r[0] != 0x10 && r[0] != 0x11 && r[0] != 0x12) {
            continue;                               // DJ / input reports: not ours
        }
        if (r[1] == devIndex && r[2] == b2 && r[3] == b3) {
            return Reply{ErrNone, Bytes(r.begin() + 4, r.end())};
        }
        // HID++ 2.0 error: [rid, dev, 0xFF, featIdx, fn|swid, code]
        // HID++ 1.0 error: [rid, dev, 0x8F, subId, reg, code] (also used by receivers
        // when the paired device does not answer)
        if (r.size() >= 6 && r[1] == devIndex && (r[2] == 0xFF || r[2] == 0x8F) &&
            r[3] == b2 && r[4] == b3) {
            return Reply{r[5] ? r[5] : uint8_t(0xFE), {}};
        }
        (void)hidpp10;
        m_events.push_back(r);
    }
}

std::deque<Bytes> HidppNode::drainEvents() {
    Bytes r;
    while (m_alive) {
        const int got = m_io->read(r, 0);
        if (got < 0) { m_alive = false; break; }
        if (got == 0) break;
        if (!r.empty() && (r[0] == 0x10 || r[0] == 0x11 || r[0] == 0x12)) m_events.push_back(r);
    }
    std::deque<Bytes> out;
    out.swap(m_events);
    return out;
}

// ------------------------------------------------------------------ names

const char *deviceKindName(int kind) {
    switch (kind) {
    case 0: return "keyboard";
    case 1: return "remote";
    case 2: return "numpad";
    case 3: return "mouse";
    case 4: return "touchpad";
    case 5: return "trackball";
    case 6: return "presenter";
    case 7: return "receiver";
    default: return "unknown";
    }
}

const char *controlName(uint16_t cid) {
    switch (cid) {
    case 0x0050: return "Left Click";
    case 0x0051: return "Right Click";
    case 0x0052: return "Middle Button";
    case 0x0053: return "Back";
    case 0x0056: return "Forward";
    case 0x0059: return "Wheel Left";
    case 0x005B: return "Wheel Left";
    case 0x005D: return "Wheel Right";
    case 0x00C3: return "Gesture Button";
    case 0x00C4: return "Wheel Mode Shift";
    case 0x00D7: return "Virtual Gesture Button";
    case 0x00FD: return "DPI Switch";
    case 0x01A0: return "Top Button";
    // keyboard controls whose function is fixed by the agent's native remap table
    // (notes/11-buttons-mapping.md §2.2)
    case 0x000D: return "Eject";
    case 0x00E2: return "Backlight Down";
    case 0x00E3: return "Backlight Up";
    case 0x0121: return "Language Switch";
    case 0x0141: return "Play/Pause";
    default: return nullptr;
    }
}

// ------------------------------------------------------------------ device

HidppDevice::HidppDevice(std::shared_ptr<HidppNode> node, uint8_t index)
    : m_node(std::move(node)), m_index(index) {}

int HidppDevice::version(uint16_t f) const {
    auto it = m_features.find(f);
    return it == m_features.end() ? -1 : it->second.version;
}

uint8_t HidppDevice::featureIndex(uint16_t f) const {
    auto it = m_features.find(f);
    return it == m_features.end() ? 0 : it->second.index;
}

uint16_t HidppDevice::featureAt(uint8_t index) const {
    for (const auto &kv : m_features)
        if (kv.second.index == index) return kv.first;
    return 0xFFFF;
}

Reply HidppDevice::call(uint16_t feature, uint8_t function, const Bytes &params) {
    if (feature != 0x0000 && !has(feature)) return Reply{ErrNoFeature, {}};
    return m_node->request(m_index, featureIndex(feature), function, params);
}

bool HidppDevice::ping() {
    // Root function 1: ping. A HID++ 1.0 device answers with an error frame instead.
    const Reply r = m_node->request(m_index, 0x00, 0x1, Bytes{0, 0, 0x5A}, 1500);
    if (!r.ok() || r.params.size() < 3) return false;
    protocolMajor = r.params[0];
    protocolMinor = r.params[1];
    return protocolMajor >= 2;
}

static std::string hex(const Bytes &b, size_t from, size_t n) {
    std::string s;
    char buf[3];
    for (size_t i = from; i < from + n && i < b.size(); ++i) {
        std::snprintf(buf, sizeof(buf), "%02X", b[i]);
        s += buf;
    }
    return s;
}

bool HidppDevice::init() {
    m_features.clear();
    m_controls.clear();
    m_features[0x0000] = FeatureInfo{0, 0, 0};

    // Root GetFeature(0x0001) -> FeatureSet index
    Reply r = m_node->request(m_index, 0x00, 0x0, Bytes{0x00, 0x01});
    if (!r.ok() || r.params.empty() || r.params[0] == 0) return false;
    const uint8_t fsIndex = r.params[0];
    m_features[0x0001] = FeatureInfo{fsIndex, r.params.size() > 1 ? r.params[1] : uint8_t(0),
                                     r.params.size() > 2 ? r.params[2] : uint8_t(0)};
    r = m_node->request(m_index, fsIndex, 0x0, {});
    if (!r.ok() || r.params.empty()) return false;
    const int count = r.params[0];
    for (int i = 1; i <= count; ++i) {
        r = m_node->request(m_index, fsIndex, 0x1, Bytes{uint8_t(i)});
        if (!r.ok() || r.params.size() < 4) continue;
        const uint16_t id = uint16_t((r.params[0] << 8) | r.params[1]);
        m_features[id] = FeatureInfo{uint8_t(i), r.params[2], r.params[3]};
    }

    // 0x0005 device name and type
    name.clear();
    r = call(0x0005, 0);
    if (r.ok() && !r.params.empty()) {
        const int len = r.params[0];
        while (int(name.size()) < len) {
            Reply part = call(0x0005, 1, Bytes{uint8_t(name.size())});
            if (!part.ok() || part.params.empty()) break;
            for (uint8_t c : part.params) {
                if (int(name.size()) >= len || c == 0) break;
                name.push_back(char(c));
            }
            if (part.params[0] == 0) break;
        }
        Reply t = call(0x0005, 2);
        if (t.ok() && !t.params.empty()) kind = t.params[0];
    }

    // 0x0003 unit ID / model ID
    r = call(0x0003, 0);
    if (r.ok() && r.params.size() >= 13) {
        unitId = hex(r.params, 1, 4);
        modelId = hex(r.params, 7, 6);
    }
    return true;
}

std::optional<hidpp::UnifiedBatteryStatus> HidppDevice::battery() {
    if (has(0x1004)) {
        Reply r = call(0x1004, 1);
        if (!r.ok()) return std::nullopt;
        return hidpp::parseUnifiedBatteryStatus(r.params, version(0x1004));
    }
    if (has(0x1000)) {
        // BatteryUnifiedLevelStatus: [level %, next level %, status]
        Reply r = call(0x1000, 0);
        if (!r.ok() || r.params.size() < 3) return std::nullopt;
        hidpp::UnifiedBatteryStatus s;
        s.percent = r.params[0];
        s.level = s.percent >= 50 ? 2 : s.percent >= 20 ? 1 : 0;
        s.charging = (r.params[2] == 1 || r.params[2] == 2) ? 1 : 0;
        return s;
    }
    if (has(0x1001)) {
        Reply r = call(0x1001, 0);
        if (!r.ok()) return std::nullopt;
        auto v = hidpp::parseBatteryVoltage(r.params);
        if (!v) return std::nullopt;
        hidpp::UnifiedBatteryStatus s;
        // rough Li-ion curve: 3.5 V empty, 4.1 V full
        s.percent = std::max(0, std::min(100, (v->millivolts - 3500) * 100 / 600));
        s.charging = v->charging ? 1 : 0;
        return s;
    }
    return std::nullopt;
}

std::optional<DpiInfo> HidppDevice::dpi() {
    if (!has(0x2201)) return std::nullopt;
    DpiInfo d;
    Bytes list;
    // the list may span several responses: params after the sensor byte, 0 terminated
    Reply r = call(0x2201, 1, Bytes{0});
    if (!r.ok() || r.params.size() < 3) return std::nullopt;
    for (size_t i = 1; i + 1 < r.params.size(); i += 2) {
        const int v = (r.params[i] << 8) | r.params[i + 1];
        if (v == 0) break;
        if ((v & 0xE000) == 0xE000) d.step = v & 0x1FFF;
        else d.levels.push_back(v);
    }
    if (d.levels.empty()) return std::nullopt;
    d.min = d.levels.front();
    d.max = d.levels.back();
    if (d.step > 0) d.levels.clear();   // range form: min, step, max
    r = call(0x2201, 2, Bytes{0});
    if (r.ok() && r.params.size() >= 3) d.current = (r.params[1] << 8) | r.params[2];
    if (r.ok() && r.params.size() >= 5) d.def = (r.params[3] << 8) | r.params[4];
    return d;
}

bool HidppDevice::setDpi(int value) {
    auto info = dpi();
    if (!info) return false;
    int v = std::max(info->min, std::min(info->max, value));
    if (info->step > 0) {
        v = hidpp::snapDpiToRange(v, info->min, info->step);
    } else if (!info->levels.empty()) {
        int best = info->levels.front();
        for (int l : info->levels)
            if (std::abs(l - v) < std::abs(best - v)) best = l;
        v = best;
    }
    return call(0x2201, 3, hidpp::encodeSensorDpi(v, 0, version(0x2201))).ok();
}

std::optional<int> HidppDevice::pointerScaling() {
    if (!has(0x2205)) return std::nullopt;
    Reply r = call(0x2205, 0);
    if (!r.ok() || r.params.size() < 2) return std::nullopt;
    return (r.params[0] << 8) | r.params[1];
}

bool HidppDevice::setPointerScaling(int value) {
    const auto b = hidpp::encodePointerScaling(value);
    return call(0x2205, 1, Bytes{b[0], b[1]}).ok();
}

std::optional<SmartShiftState> HidppDevice::smartShift() {
    SmartShiftState s;
    if (has(0x2111)) {
        Reply c = call(0x2111, 0);
        if (c.ok() && c.params.size() >= 4) {
            s.tunable = c.params[0] & 1;
            s.defaultTorque = c.params[2];
            s.maxForce = c.params[3];
        }
        Reply r = call(0x2111, 1);
        if (!r.ok() || r.params.size() < 3) return std::nullopt;
        s.ratchet = r.params[0] == 2;
        s.threshold = r.params[1];
        s.torque = r.params[2];
        return s;
    }
    if (has(0x2110)) {
        Reply r = call(0x2110, 0);
        if (!r.ok() || r.params.size() < 2) return std::nullopt;
        s.ratchet = r.params[0] == 2;
        s.threshold = r.params[1];
        return s;
    }
    return std::nullopt;
}

bool HidppDevice::setSmartShift(bool ratchet, int threshold, int torque) {
    // wheel mode: 1 = free spin, 2 = ratchet; 0 in any field leaves it unchanged
    const uint8_t mode = ratchet ? 2 : 1;
    const uint8_t th = uint8_t(std::max(0, std::min(255, threshold)));
    if (has(0x2111))
        return call(0x2111, 2, Bytes{mode, th, uint8_t(std::max(0, std::min(255, torque)))}).ok();
    if (has(0x2110)) return call(0x2110, 1, Bytes{mode, th}).ok();
    return false;
}

std::optional<WheelState> HidppDevice::wheel() {
    if (!has(0x2121)) return std::nullopt;
    WheelState w;
    Reply c = call(0x2121, 0);
    if (c.ok() && !c.params.empty() && c.params[0]) w.multiplier = c.params[0];
    Reply r = call(0x2121, 1);
    if (!r.ok() || r.params.empty()) return std::nullopt;
    w.diverted = r.params[0] & 0x01;
    w.hiRes = r.params[0] & 0x02;
    w.inverted = r.params[0] & 0x04;
    return w;
}

bool HidppDevice::setWheel(bool hiRes, bool inverted) {
    auto cur = wheel();
    if (!cur) return false;
    const uint8_t flags = uint8_t((cur->diverted ? 1 : 0) | (hiRes ? 2 : 0) | (inverted ? 4 : 0));
    return call(0x2121, 2, Bytes{flags, 0, 0}).ok();
}

std::optional<HostsState> HidppDevice::hosts() {
    if (!has(0x1814)) return std::nullopt;
    Reply r = call(0x1814, 0);
    if (!r.ok() || r.params.size() < 2) return std::nullopt;
    return HostsState{r.params[0], r.params[1]};
}

bool HidppDevice::setHost(int host) {
    if (!has(0x1814)) return false;
    // The device switches away immediately and usually does not answer.
    m_node->request(m_index, featureIndex(0x1814), 1, Bytes{uint8_t(host)}, 300);
    return true;
}

std::vector<Control> HidppDevice::controls() {
    if (!m_controls.empty() || !has(0x1B04)) return m_controls;
    Reply r = call(0x1B04, 0);
    if (!r.ok() || r.params.empty()) return m_controls;
    for (int i = 0; i < r.params[0]; ++i) {
        Reply c = call(0x1B04, 1, Bytes{uint8_t(i)});
        if (!c.ok() || c.params.size() < 9) continue;
        Control k;
        k.cid = uint16_t((c.params[0] << 8) | c.params[1]);
        k.tid = uint16_t((c.params[2] << 8) | c.params[3]);
        k.flags = c.params[4];
        k.pos = c.params[5];
        k.group = c.params[6];
        k.gmask = c.params[7];
        k.xflags = c.params[8];
        m_controls.push_back(k);
    }
    return m_controls;
}

bool HidppDevice::setReporting(hidpp::ReportingOp op, const hidpp::ReportingArgs &args) {
    const auto q = hidpp::setCtrlIdReporting(op, args);
    return call(0x1B04, 3, Bytes(q.begin(), q.end())).ok();
}

// ------------------------------------------------------------------ keyboard

namespace {
// The agent reports the level as 0 unless BacklightStatus is 2 (ENABLED) or above 3.
int reportedLevel(int level, int status) {
    return (status == 2 || status > 3) ? level : 0;
}
} // namespace

std::optional<BacklightState> HidppDevice::backlight() {
    BacklightState b;
    if (has(0x1982)) {
        b.feature = 0x1982;
        Reply r = call(0x1982, 0);           // GetBacklightConfig
        if (!r.ok()) return std::nullopt;
        auto cfg = hidpp::parseBacklight1982Config(r.params);
        if (!cfg) return std::nullopt;
        b.config = *cfg;
        b.enabled = cfg->enabled;
        b.mode = cfg->mode;
        b.manualLevel = cfg->level;
        b.powerSave = cfg->powerSave;
        Reply i = call(0x1982, 2);           // GetBacklightInfo
        if (i.ok() && i.params.size() >= 4) {
            b.status = i.params[2];
            b.level = reportedLevel(i.params[1], b.status);
            b.effect = i.params[3];
        }
        return b;
    }
    if (has(0x1983)) {
        b.feature = 0x1983;
        Reply r = call(0x1983, 1);           // GetBacklightConfig
        if (!r.ok() || r.params.size() < 3) return std::nullopt;
        b.duration = (r.params[0] << 8) | r.params[1];
        b.configByte2 = r.params[2];
        b.enabled = r.params[2] & 0x01;
        b.handDetection = r.params[2] & 0x08;
        Reply i = call(0x1983, 3);           // GetBacklightInfo
        if (i.ok() && i.params.size() >= 3) {
            b.status = i.params[2];
            b.level = reportedLevel(i.params[1], b.status);
        }
        return b;
    }
    return std::nullopt;
}

static bool write1983(HidppDevice &d, const BacklightState &b, int duration, bool enabled,
                      bool handDetection) {
    const uint16_t dur = uint16_t(std::max(0, std::min(0xFFFF, duration)));
    return d.call(0x1983, 2, hidpp::encodeBacklight1983Config(dur, enabled, handDetection,
                                                             b.configByte2)).ok();
}

bool HidppDevice::setBacklightEnabled(bool on) {
    auto b = backlight();
    if (!b) return false;
    if (b->feature == 0x1983) return write1983(*this, *b, b->duration, on, b->handDetection);
    hidpp::Backlight1982Config c = b->config;
    c.enabled = on;
    return call(0x1982, 1, hidpp::encodeBacklight1982Config(c)).ok();
}

bool HidppDevice::setBacklightLevel(int mode, int level) {
    auto b = backlight();
    if (!b || b->feature != 0x1982) return false;
    hidpp::Backlight1982Config c = b->config;
    if (mode >= 0) c.mode = std::min(mode, 7);
    // the level range is not decoded; the byte is sent as is
    if (level >= 0) c.level = std::min(level, 255);
    return call(0x1982, 1, hidpp::encodeBacklight1982Config(c)).ok();
}

bool HidppDevice::setBacklightPowerSave(bool on) {
    auto b = backlight();
    if (!b || b->feature != 0x1982) return false;
    hidpp::Backlight1982Config c = b->config;
    c.powerSave = on;
    return call(0x1982, 1, hidpp::encodeBacklight1982Config(c)).ok();
}

bool HidppDevice::setBacklightEffect(int effect) {
    if (!has(0x1982) || effect < 0 || effect > 0xFF) return false;
    if (version(0x1982) >= 3) return call(0x1982, 3, Bytes{uint8_t(effect)}).ok();
    auto b = backlight();
    if (!b) return false;
    return call(0x1982, 1, hidpp::encodeBacklight1982Config(b->config, effect)).ok();
}

bool HidppDevice::setBacklightDuration(int duration) {
    auto b = backlight();
    if (!b || b->feature != 0x1983) return false;
    return write1983(*this, *b, duration, b->enabled, b->handDetection);
}

bool HidppDevice::setBacklightHandDetection(bool on) {
    auto b = backlight();
    if (!b || b->feature != 0x1983) return false;
    return write1983(*this, *b, b->duration, b->enabled, on);
}

std::optional<FnInversionState> HidppDevice::fnInversion() {
    FnInversionState f;
    if (has(0x40A3)) {
        // per-host state; the agent asks for the current host
        f.feature = 0x40A3;
        int host = 0;
        if (auto h = hosts()) host = h->current;
        Reply r = call(0x40A3, 0, Bytes{uint8_t(host)});
        if (!r.ok() || r.params.size() < 4) return std::nullopt;
        f.host = r.params[0];
        f.inverted = r.params[1] != 0;
        f.defaultState = r.params[2] != 0;
        f.lock = r.params[3];
        return f;
    }
    if (has(0x40A2)) {
        f.feature = 0x40A2;
        // request byte 0 is sent as zero, like the agent (its purpose is not decoded)
        Reply r = call(0x40A2, 0, Bytes{0});
        if (!r.ok() || r.params.size() < 2) return std::nullopt;
        f.inverted = r.params[0] != 0;
        f.defaultState = r.params[1] != 0;
        return f;
    }
    if (has(0x40A0)) {
        f.feature = 0x40A0;
        Reply r = call(0x40A0, 0);
        if (!r.ok() || r.params.empty()) return std::nullopt;
        f.inverted = (r.params[0] & 0x0F) == 1;   // only the low nibble is the flag
        return f;
    }
    return std::nullopt;
}

bool HidppDevice::setFnInversion(bool inverted) {
    const uint8_t v = inverted ? 1 : 0;
    if (has(0x40A3)) {
        int host = 0;
        if (auto h = hosts()) host = h->current;
        return call(0x40A3, 1, Bytes{uint8_t(host), v}).ok();
    }
    if (has(0x40A2)) return call(0x40A2, 1, Bytes{v}).ok();
    if (has(0x40A0)) return call(0x40A0, 1, Bytes{v}).ok();
    return false;
}

// ------------------------------------------------------------------ events

DeviceEvent decodeEvent(const HidppDevice &dev, const Bytes &r) {
    DeviceEvent e;
    if (r.size() < 4 || r[1] != dev.index()) return e;
    // receiver device-connection notification (HID++ 1.0, sub-ID 0x41):
    // byte 4 bit 6 set = link not established
    if (r[2] == 0x41 && r.size() >= 5) {
        e.kind = DeviceEvent::Connection;
        e.linkUp = (r[4] & 0x40) == 0;
        return e;
    }
    if ((r[3] & 0x0F) != 0) return e;                 // a response, not an event
    const uint16_t feature = dev.featureAt(r[2]);
    const uint8_t event = r[3] >> 4;
    const Bytes p(r.begin() + 4, r.end());
    if (feature == 0x1004 && event == 0) {
        e.kind = DeviceEvent::Battery;
        e.battery = hidpp::parseUnifiedBatteryEvent(p);
    } else if (feature == 0x1B04 && event == 0) {
        e.kind = DeviceEvent::DivertedButtons;
        for (size_t i = 0; i + 1 < p.size() && i < 8; i += 2) {
            const uint16_t cid = uint16_t((p[i] << 8) | p[i + 1]);
            if (cid) e.pressed.push_back(cid);
        }
    } else if (feature == 0x1B04 && event == 1 && p.size() >= 4) {
        // DivertedRawMouseXY: dx, dy as int16 big-endian
        e.kind = DeviceEvent::RawXY;
        e.dx = int16_t(uint16_t((p[0] << 8) | p[1]));
        e.dy = int16_t(uint16_t((p[2] << 8) | p[3]));
    } else if (feature == 0x2121 && event == 1) {
        e.kind = DeviceEvent::WheelSwitch;
    } else if ((feature == 0x1982 || feature == 0x1983) && event == 0 && p.size() >= 3) {
        // byte 0 not decoded, byte 1 = level, byte 2 = BacklightStatus
        e.kind = DeviceEvent::Backlight;
        e.status = p[2];
        e.level = reportedLevel(p[1], e.status);
    } else if (feature == 0x1D4B && event == 0) {
        // WirelessDeviceStatus broadcast after a (re)connection: diverts and remaps
        // were reset, the host has to configure the device again
        e.kind = DeviceEvent::Reconfigure;
    } else if (feature == 0x40A3 && p.size() >= 4) {
        // same layout as GetGlobalFnInversion: host, state, default, lock
        e.kind = DeviceEvent::FnInversion;
        e.fnInverted = p[1] != 0;
    }
    return e;
}

} // namespace hid
