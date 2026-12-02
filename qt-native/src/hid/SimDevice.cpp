#include "SimDevice.h"
#include <cstring>

namespace hid {

SimDevice::SimDevice(std::string name, uint8_t kind, std::vector<uint8_t> unitId,
                     std::vector<uint8_t> modelId, std::vector<Control> controls)
    : m_name(std::move(name)), m_kind(kind), m_unitId(std::move(unitId)),
      m_modelId(std::move(modelId)), m_controls(std::move(controls)) {}

uint8_t SimDevice::indexOf(uint16_t f) const {
    for (size_t i = 0; i < m_features.size(); ++i)
        if (m_features[i] == f) return uint8_t(i);
    return 0;
}

uint8_t SimDevice::featureVersion(uint16_t id) const {
    return id == 0x1004 ? 3 : id == 0x2201 ? 2 : id == 0x1B04 ? 5 : 0;
}

SimDevice::Reporting SimDevice::reporting(uint16_t cid) const {
    auto it = m_reporting.find(cid);
    return it == m_reporting.end() ? Reporting{0, cid} : it->second;
}

void SimDevice::reply(uint8_t rid, uint8_t feat, uint8_t fnSwid, const Bytes &params) {
    Bytes r(rid == 0x10 ? 7 : 20, 0);
    r[0] = rid; r[1] = 0xFF; r[2] = feat; r[3] = fnSwid;
    for (size_t i = 0; i < params.size() && 4 + i < r.size(); ++i) r[4 + i] = params[i];
    m_out.push_back(r);
}

void SimDevice::error(uint8_t rid, uint8_t feat, uint8_t fnSwid, uint8_t code) {
    Bytes r(rid == 0x10 ? 7 : 20, 0);
    r[0] = rid; r[1] = 0xFF; r[2] = 0xFF; r[3] = feat; r[4] = fnSwid; r[5] = code;
    m_out.push_back(r);
}

bool SimDevice::write(const Bytes &q) {
    if (q.size() < 7 || q[1] != 0xFF) return true;   // only answers device index 0xFF
    const uint8_t rid = 0x11, feat = q[2], fnSwid = q[3], fn = fnSwid >> 4;
    const uint8_t *p = q.data() + 4;
    if (feat >= m_features.size()) { error(rid, feat, fnSwid, 0x02); return true; }
    const size_t nControls = m_controls.size();
    switch (m_features[feat]) {
    case 0x0000:
        if (fn == 0) {
            const uint16_t want = uint16_t((p[0] << 8) | p[1]);
            const uint8_t idx = indexOf(want);
            reply(rid, feat, fnSwid, Bytes{idx, 0, uint8_t(idx ? 1 : 0)});
        } else if (fn == 1) {
            reply(rid, feat, fnSwid, Bytes{4, 5, p[2]});
        }
        break;
    case 0x0001:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{uint8_t(m_features.size() - 1)});
        else if (fn == 1 && p[0] < m_features.size()) {
            const uint16_t id = m_features[p[0]];
            reply(rid, feat, fnSwid, Bytes{uint8_t(id >> 8), uint8_t(id), 0, featureVersion(id)});
        }
        break;
    case 0x0003:
        if (fn == 0) {
            Bytes r{3};
            r.insert(r.end(), m_unitId.begin(), m_unitId.end());
            r.push_back(0x00);
            r.push_back(0x0E);
            r.insert(r.end(), m_modelId.begin(), m_modelId.end());
            reply(rid, feat, fnSwid, r);
        }
        break;
    case 0x0005:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{uint8_t(m_name.size())});
        else if (fn == 1) {
            Bytes s;
            for (size_t i = p[0]; i < m_name.size() && s.size() < 16; ++i) s.push_back(uint8_t(m_name[i]));
            reply(rid, feat, fnSwid, s);
        } else if (fn == 2) reply(rid, feat, fnSwid, Bytes{m_kind});
        break;
    case 0x1004:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{0x0F, 0x03});
        else if (fn == 1) {
            const uint8_t lvl = m_battery >= 50 ? 0x08 : m_battery >= 20 ? 0x04 : 0x02;
            reply(rid, feat, fnSwid, Bytes{uint8_t(m_battery), lvl, uint8_t(m_charging ? 1 : 0),
                                           uint8_t(m_charging ? 1 : 0)});
        }
        break;
    case 0x1814:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{3, uint8_t(m_host), 0, 0});
        else if (fn == 1) m_host = p[0];                 // switches away, no answer
        break;
    case 0x1B04:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{uint8_t(nControls)});
        else if (fn == 1 && p[0] < nControls) {
            const Control &c = m_controls[p[0]];
            reply(rid, feat, fnSwid, Bytes{uint8_t(c.cid >> 8), uint8_t(c.cid), uint8_t(c.tid >> 8),
                                           uint8_t(c.tid), c.flags, p[0], c.group, c.gmask, c.xflags});
        } else if (fn == 2) {
            const uint16_t cid = uint16_t((p[0] << 8) | p[1]);
            const Reporting r = reporting(cid);
            reply(rid, feat, fnSwid, Bytes{p[0], p[1], r.flags, uint8_t(r.remap >> 8), uint8_t(r.remap), 0});
        } else if (fn == 3) {
            const uint16_t cid = uint16_t((p[0] << 8) | p[1]);
            Reporting r = reporting(cid);
            if (p[2] & 0x02) r.flags = uint8_t((r.flags & ~0x01) | (p[2] & 0x01));   // divert valid
            const uint16_t remap = uint16_t((p[3] << 8) | p[4]);
            if (remap) r.remap = remap;
            m_reporting[cid] = r;
            reply(rid, feat, fnSwid, Bytes(p, p + 6));
        }
        break;
    default:
        if (!handle(m_features[feat], rid, feat, fnSwid, fn, p)) error(rid, feat, fnSwid, 0x02);
    }
    return true;
}

int SimDevice::read(Bytes &report, int) {
    if (m_out.empty()) return 0;
    report = m_out.front();
    m_out.pop_front();
    return 1;
}

void SimDevice::pressButtons(std::vector<uint16_t> cids) {
    Bytes params;
    for (uint16_t c : cids) { params.push_back(uint8_t(c >> 8)); params.push_back(uint8_t(c)); }
    reply(0x11, indexOf(0x1B04), 0x00, params);
}

void SimDevice::moveRawXY(int dx, int dy) {
    const uint16_t x = uint16_t(int16_t(dx)), y = uint16_t(int16_t(dy));
    reply(0x11, indexOf(0x1B04), 0x10,
          Bytes{uint8_t(x >> 8), uint8_t(x), uint8_t(y >> 8), uint8_t(y)});
}

void SimDevice::setBattery(int percent, bool charging) {
    m_battery = percent;
    m_charging = charging;
    reply(0x11, indexOf(0x1004), 0x00,
          Bytes{uint8_t(percent), uint8_t(percent >= 50 ? 0x08 : 0x04), uint8_t(charging ? 1 : 0), 0});
}

// ------------------------------------------------------------------ mouse

// cid, tid, flags (0x10 reprogrammable, 0x20 divertable), group, gmask, xflags
SimMouse::SimMouse()
    : SimDevice("MX Anywhere 3S", 3, {0x1A, 0x2B, 0x3C, 0x4D}, {0xB0, 0x37, 0x00, 0x00, 0x00, 0x00},
                {{0x0050, 0x0038, 0x01, 0, 0, 0},
                 {0x0051, 0x0039, 0x01, 0, 0, 0},
                 {0x0052, 0x003A, 0x31, 1, 0x01, 0x01},
                 {0x0053, 0x003C, 0x31, 1, 0x01, 0x01},
                 {0x0056, 0x003E, 0x31, 1, 0x01, 0x01},
                 {0x00C4, 0x009D, 0x31, 2, 0x00, 0x01},
                 {0x00C3, 0x00A9, 0x31, 3, 0x00, 0x01}}) {   // gesture button (raw-XY capable)
    m_features = {0x0000, 0x0001, 0x0003, 0x0005, 0x1004, 0x1814,
                  0x1B04, 0x2110, 0x2121, 0x2201};
}

bool SimMouse::handle(uint16_t feature, uint8_t rid, uint8_t feat, uint8_t fnSwid, uint8_t fn,
                      const uint8_t *p) {
    switch (feature) {
    case 0x2110:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{m_ratchet, m_threshold});
        else if (fn == 1) {
            if (p[0]) m_ratchet = p[0];
            if (p[1]) m_threshold = p[1];
            reply(rid, feat, fnSwid, Bytes{m_ratchet, m_threshold});
        }
        break;
    case 0x2121:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{8, 0x0C, 0, 0});
        else if (fn == 1) reply(rid, feat, fnSwid, Bytes{m_wheel, 0, 0});
        else if (fn == 2) { m_wheel = p[0] & 0x07; reply(rid, feat, fnSwid, Bytes{m_wheel, 0, 0}); }
        break;
    case 0x2201:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{1});
        else if (fn == 1) reply(rid, feat, fnSwid, Bytes{0, 0x00, 0xC8, 0xE0, 0x32, 0x1F, 0x40, 0, 0});
        else if (fn == 2) reply(rid, feat, fnSwid, Bytes{0, uint8_t(m_dpi >> 8), uint8_t(m_dpi), 0x03, 0xE8});
        else if (fn == 3) { m_dpi = (p[1] << 8) | p[2]; reply(rid, feat, fnSwid, Bytes{0}); }
        break;
    default:
        return false;
    }
    return true;
}

// ------------------------------------------------------------------ keyboard

// Keyboard controls: flags 0x30 = reprogrammable + divertable, no group (divert only).
// 0x00E2 / 0x00E3 / 0x0141 follow the agent's native remap table; the other two are
// placeholders for F-row keys whose CIDs the notes do not name.
SimKeyboard::SimKeyboard(uint16_t backlightFeature, uint16_t fnFeature, int backlightVersion)
    : SimDevice("MX Keys S", 0, {0x5E, 0x6F, 0x70, 0x81}, {0xB3, 0x78, 0x00, 0x00, 0x00, 0x00},
                {{0x00E2, 0x00E2, 0x30, 0, 0, 0},
                 {0x00E3, 0x00E3, 0x30, 0, 0, 0},
                 {0x00C7, 0x00C7, 0x30, 0, 0, 0},
                 {0x00E0, 0x00E0, 0x30, 0, 0, 0},
                 {0x0141, 0x0141, 0x30, 0, 0, 0}}),
      m_blVersion(backlightVersion) {
    m_features = {0x0000, 0x0001, 0x0003, 0x0005, 0x1004, 0x1814, 0x1B04, backlightFeature};
    if (fnFeature) m_features.push_back(fnFeature);
}

uint8_t SimKeyboard::featureVersion(uint16_t id) const {
    if (id == 0x1982) return uint8_t(m_blVersion);
    return SimDevice::featureVersion(id);
}

void SimKeyboard::setBacklightLevelEvent(int level) {
    m_blLevel = level;
    const uint16_t f = indexOf(0x1982) ? 0x1982 : 0x1983;
    reply(0x11, indexOf(f), 0x00, Bytes{0, uint8_t(level), 2, uint8_t(m_blEffect)});
}

bool SimKeyboard::handle(uint16_t feature, uint8_t rid, uint8_t feat, uint8_t fnSwid, uint8_t fn,
                         const uint8_t *p) {
    const uint8_t status = m_blEnabled ? 2 : 0;
    switch (feature) {
    case 0x1982:
        if (fn == 0) {          // GetBacklightConfig
            const uint8_t b1 = uint8_t((m_undecoded & 0x03) | (m_powerSave ? 0x04 : 0) | (m_blMode << 3));
            reply(rid, feat, fnSwid, Bytes{uint8_t(m_blEnabled), b1, 0x00, 0x7F, 0, uint8_t(m_blLevel),
                                           0x2C, 0x01, 0x58, 0x02, 0x10, 0x0E, 0x10, 0x0E});
        } else if (fn == 1) {   // SetBacklightConfig
            m_blEnabled = p[0] & 1;
            m_undecoded = p[1] & 0x03;
            m_powerSave = p[1] & 0x04;
            m_blMode = (p[1] >> 3) & 7;
            if (p[2] != 0xFF) m_blEffect = p[2];
            if (m_blMode == 3 || m_blMode == 4) m_blLevel = p[3];
            reply(rid, feat, fnSwid, {});
        } else if (fn == 2) {   // GetBacklightInfo
            reply(rid, feat, fnSwid, Bytes{9, uint8_t(m_blLevel), status, uint8_t(m_blEffect),
                                           0x2C, 0x01, 0x58, 0x02, 0x10, 0x0E, 0x10, 0x0E});
        } else if (fn == 3) {   // SetBacklightEffect
            m_blEffect = p[0];
            reply(rid, feat, fnSwid, {});
        } else return false;
        return true;
    case 0x1983:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{0x0F});
        else if (fn == 1)
            reply(rid, feat, fnSwid, Bytes{uint8_t(m_duration >> 8), uint8_t(m_duration),
                                           uint8_t((m_blEnabled ? 1 : 0) | (m_undecoded & 0x06) |
                                                   (m_handDetection ? 0x08 : 0))});
        else if (fn == 2) {
            m_duration = (p[0] << 8) | p[1];
            m_blEnabled = p[2] & 0x01;
            m_undecoded = p[2] & 0x06;
            m_handDetection = p[2] & 0x08;
            reply(rid, feat, fnSwid, {});
        } else if (fn == 3) reply(rid, feat, fnSwid, Bytes{9, uint8_t(m_blLevel), status});
        else return false;
        return true;
    case 0x40A0:
        // the high nibble is set to check that only the low nibble is read
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{uint8_t(0x30 | (m_fnInverted ? 1 : 0))});
        else if (fn == 1) { m_fnInverted = p[0] != 0; reply(rid, feat, fnSwid, Bytes{p[0]}); }
        else return false;
        return true;
    case 0x40A2:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{uint8_t(m_fnInverted), 0});
        else if (fn == 1) { m_fnInverted = p[0] != 0; reply(rid, feat, fnSwid, Bytes{p[0], 0}); }
        else return false;
        return true;
    case 0x40A3:
        if (fn == 0) reply(rid, feat, fnSwid, Bytes{p[0], uint8_t(m_fnInverted), 0, 0});
        else if (fn == 1) {
            m_fnHost = p[0];
            m_fnInverted = p[1] != 0;
            reply(rid, feat, fnSwid, Bytes{p[0], p[1], 0, 0});
        } else return false;
        return true;
    default:
        return false;
    }
}

} // namespace hid
