#include "HidppCodec.h"
#include <algorithm>
#include <cmath>

namespace hidpp {

// ---------------------------------------------------------------- VLP

std::vector<Bytes> buildVlpPackets(Bytes cmd, devio::DeviceInterface iface, int payload) {
    std::vector<Bytes> out;
    if (cmd.size() < 4 || payload <= 0) return out;
    if (iface == devio::DeviceInterface::NormalVLP) cmd[0] = 0x13;
    if (iface == devio::DeviceInterface::ExtendedVLP) cmd[0] = 0x14;

    const size_t chunk = payload > 4 ? size_t(payload - 4) : 1;
    const size_t data = cmd.size() - 4;
    const size_t count = data > 0 ? (data + chunk - 1) / chunk : 1;

    for (size_t i = 0; i < count; ++i) {
        Bytes p(chunk + 5, 0);
        std::copy(cmd.begin(), cmd.begin() + 4, p.begin());
        uint8_t seq = (i == 0) ? 0x80 : uint8_t(i & 0x0F);
        if (i == count - 1) seq |= 0x40;
        seq |= 0x20;
        p[4] = seq;
        const size_t from = 4 + i * chunk;
        const size_t to = std::min(cmd.size(), from + chunk);
        if (from < to) std::copy(cmd.begin() + long(from), cmd.begin() + long(to), p.begin() + 5);
        out.push_back(std::move(p));
    }
    return out;
}

VlpReassembler::Result VlpReassembler::feed(const Bytes &pkt) {
    if (m_complete || pkt.size() < 3) return Result::Ignored;
    if (pkt[2] == 0xFF || pkt[2] == 0x8F) {          // HID++ 2.0 / 1.0 error frame
        m_response = pkt;
        m_complete = true;
        return Result::Error;
    }
    if (pkt.size() < 5) return Result::Ignored;
    const uint8_t s = pkt[4];
    if ((s & 0x0F) != (m_acked & 0x0F)) return Result::Ignored;   // unexpected SEQN

    if (m_acked >= m_sent) {                         // response continuation
        ++m_acked;
        m_response.insert(m_response.end(), pkt.begin() + 5, pkt.end());
    } else {
        ++m_acked;
        if (m_acked != m_count) return Result::Ack;  // ACK of command packet (0xE0 | n)
        m_response.assign(pkt.begin(), pkt.begin() + 4);   // reply to the last packet
        m_response.insert(m_response.end(), pkt.begin() + 5, pkt.end());
    }
    if (s & 0x40) { m_complete = true; return Result::Complete; }
    return Result::Partial;
}

// ---------------------------------------------------------------- battery

static int lowestLevelBit(uint8_t b, int fallback) {
    for (int i = 0; i < 4; ++i)
        if (b & (1 << i)) return i;
    return fallback;
}

std::optional<UnifiedBatteryStatus> parseUnifiedBatteryStatus(const Bytes &r, int version) {
    const size_t need = version >= 5 ? 6 : version == 4 ? 5 : 4;
    if (r.size() < need) return std::nullopt;
    UnifiedBatteryStatus s;
    s.percent = r[0];
    s.level = lowestLevelBit(r[1], 0);   // no bit set: treated as critical [?]
    s.charging = r[2];
    s.externalPower = r[3];
    if (version >= 4) s.fastCharging = r[4] != 0;
    if (version >= 5) s.removable = r[5] != 0;
    if (s.charging == 4) return std::nullopt;
    return s;
}

UnifiedBatteryStatus parseUnifiedBatteryEvent(const Bytes &r) {
    UnifiedBatteryStatus s;
    auto at = [&](size_t i) { return i < r.size() ? r[i] : uint8_t(0); };
    s.percent = at(0);
    const uint8_t lv = at(1);
    s.level = (lv & 0x07) ? lowestLevelBit(lv, 3) : 3;
    s.charging = at(2) & 7;
    s.externalPower = at(3) & 7;
    s.fastCharging = at(4) & 1;
    s.removable = at(5) & 1;
    return s;
}

int unifiedBatteryLevelPercent(int level) {
    static const int t[] = {15, 30, 50, 100};
    return (level >= 0 && level < 4) ? t[level] : 0;
}

std::optional<BatteryVoltage> parseBatteryVoltage(const Bytes &r) {
    if (r.size() < 3) return std::nullopt;
    BatteryVoltage v;
    v.millivolts = (r[0] << 8) | r[1];
    v.charging = (r[2] & 0x80) != 0;
    v.full = (r[2] & 0x07) == 1;
    return v;
}

// ---------------------------------------------------------------- backlight

const char *backlightEffectName(int v) {
    static const char *const t[] = {"StaticEffect", "NoneEffect", "BreathingLightEffect",
                                    "ContrastEffect", "ReactionEffect", "RandomEffect",
                                    "WavesEffect"};
    if (v >= 0 && v < 7) return t[v];
    if (v == 255) return "DoNotChangeTheCurrentEffect";
    return "Unknown";
}

const char *backlightModeName(int v) {
    static const char *const t[] = {"BLModeNone", "BLModeAutomatic", "BLModeTemporaryManual",
                                    "BLModePermanentManual", "BLModeBasicManual"};
    return (v >= 0 && v < 5) ? t[v] : "Unknown";
}

const char *backlightStatusName(int v) {
    switch (v) {
    case 0: return "SETTING_DISABLED";
    case 1: return "LOW_POWER";
    case 3: return "ALS_SATURATED";
    default: return "ENABLED";
    }
}

std::optional<Backlight1982Config> parseBacklight1982Config(const Bytes &r) {
    if (r.size() < 14) return std::nullopt;
    Backlight1982Config c;
    c.enabled = r[0] & 1;
    c.byte1 = r[1];
    c.powerSave = (r[1] >> 2) & 1;
    c.mode = (r[1] >> 3) & 7;
    c.options = r[2];
    c.effects = r[3];
    c.level = r[5];
    for (int i = 0; i < 4; ++i)
        c.durations[size_t(i)] = uint16_t(r[size_t(6 + 2 * i)] | (r[size_t(7 + 2 * i)] << 8));
    return c;
}

Bytes encodeBacklight1982Config(const Backlight1982Config &cfg, int effect) {
    Bytes q(12, 0);
    q[0] = cfg.enabled ? 1 : 0;
    q[1] = uint8_t((cfg.byte1 & 0x03) | (cfg.powerSave ? 0x04 : 0) | ((cfg.mode & 7) << 3));
    q[2] = uint8_t(effect);
    if (cfg.mode == 3 || cfg.mode == 4) q[3] = uint8_t(cfg.level);
    for (int i = 0; i < 4; ++i) {
        q[size_t(4 + 2 * i)] = uint8_t(cfg.durations[size_t(i)] & 0xFF);
        q[size_t(5 + 2 * i)] = uint8_t(cfg.durations[size_t(i)] >> 8);
    }
    return q;
}

Bytes encodeBacklight1983Config(uint16_t duration, bool enabled, bool handDetection,
                                uint8_t currentByte2) {
    return Bytes{uint8_t(duration >> 8), uint8_t(duration & 0xFF),
                 uint8_t((enabled ? 1 : 0) | (currentByte2 & 0x06) | (handDetection ? 0x08 : 0))};
}

// ---------------------------------------------------------------- buttons

uint16_t mouseButtonCid(int n) {
    static const uint16_t t[26] = {
        0x0000, 0x0050, 0x0051, 0x0052, 0x0053, 0x0056, 0x0059, 0x005A, 0x005C,
        0x005E, 0x005F, 0x0060, 0x0061, 0x0062, 0x0063, 0x0064, 0x0065, 0x0066,
        0x0067, 0x0068, 0x0069, 0x006A, 0x006B, 0x006C, 0x006D, 0x00C4};
    return (n >= 0 && n < 26) ? t[n] : 0;
}

std::array<uint8_t, 6> setCtrlIdReporting(ReportingOp op, const ReportingArgs &a) {
    const uint8_t A = a.analytics ? 0x03 : 0x00;
    uint8_t flags = 0, flags2 = 0x08;
    uint16_t remap = a.cid;
    switch (op) {
    case ReportingOp::Divert:
        flags = a.rawXy ? 0x33 : (a.rawXyCapable ? 0x23 : 0x03);
        flags2 = uint8_t((a.rawWheel ? 0x0C : 0x08) | A);
        break;
    case ReportingOp::Undivert:
        flags = a.rawXyCapable ? 0x22 : 0x02;
        flags2 = a.analytics ? 0x0B : 0x08;
        break;
    case ReportingOp::Remap:
        flags = a.rawXyCapable ? 0x22 : 0x02;
        remap = a.target;
        flags2 = 0x08;
        break;
    }
    return {uint8_t(a.cid >> 8), uint8_t(a.cid & 0xFF), flags,
            uint8_t(remap >> 8), uint8_t(remap & 0xFF), flags2};
}

// ---------------------------------------------------------------- pointer / haptics

int pointerSpeedValue(double s, int minV, int defV, int maxV) {
    s = std::clamp(s, -1.0, 1.0);
    const double a = std::fabs(s);
    const double e = s < 0 ? minV : maxV;
    const double v = std::pow(double(defV), 1.0 - a) * double(std::pow(float(e), float(a)));
    return int(std::lround(v));   // round to nearest, ties away from zero
}

int snapDpiToRange(int dpi, int minDpi, int steps) {
    if (steps <= 0 || dpi < minDpi) return dpi < minDpi ? minDpi : dpi;
    return minDpi + ((dpi - minDpi + steps / 2) / steps) * steps;
}

std::array<uint8_t, 2> encodePointerScaling(int value) {
    return {uint8_t((value >> 8) & 0xFF), uint8_t(value & 0xFF)};
}

Bytes encodeSensorDpi(int dpi, int dpiLevel, int featureVersion) {
    Bytes q{0x00, uint8_t((dpi >> 8) & 0xFF), uint8_t(dpi & 0xFF)};
    if (featureVersion >= 2) q.push_back(uint8_t(dpiLevel));
    return q;
}

const char *hapticWaveformName(int id) {
    static const char *const t[] = {
        "SHARP_STATE_CHANGE", "DAMP_STATE_CHANGE", "SHARP_COLLISION", "DAMP_COLLISION",
        "SUBTLE_COLLISION", "HAPPY_ALERT", "ANGRY_ALERT", "COMPLETED", "SQUARE", "WAVE",
        "FIREWORK", "MAD", "KNOCK", "JINGLE", "RINGING", "SIMPLE_BREATHING", "BOX_BREATHING",
        "BELLY_BREATHING", "TIMER", "START_END_BREATHING_SIGNAL"};
    if (id >= 0 && id < 20) return t[id];
    if (id == 255) return "NONE";
    return "";   // e.g. 27: supported bit exists, no name in the agent
}

std::array<uint8_t, 2> encodeHapticConfig(bool enabled, bool powerSave, int level) {
    return {uint8_t((enabled ? 1 : 0) | (powerSave ? 2 : 0)), uint8_t(level & 0xFF)};
}

bool hapticWaveformSupported(const Bytes &caps, int id) {
    if (caps.size() < 8 || id < 0 || id > 31) return false;
    const uint32_t bits = (uint32_t(caps[4]) << 24) | (uint32_t(caps[5]) << 16) |
                          (uint32_t(caps[6]) << 8) | uint32_t(caps[7]);
    return (bits >> id) & 1;
}

} // namespace hidpp
