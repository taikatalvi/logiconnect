#pragma once
// HID++ encoders/decoders that follow what the Logi agent actually sends and parses.
// Each block names the note it implements. No Qt dependency.
#include "DevioEnums.h"
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace hidpp {

using Bytes = std::vector<uint8_t>;

// ---------------------------------------------------------------------------
// VLP send / reassembly (notes/09-transport-tail.md §1)
// ---------------------------------------------------------------------------

// Splits a full command [rid, dev, feat, fn|swid, params...] into VLP packets.
// payload = HID output payload size without the report-id byte (e.g. 31 for 0x13).
// Byte 0 is rewritten to 0x13 (NormalVLP) or 0x14 (ExtendedVLP). Every packet is
// payload + 1 bytes: cmd[0..3], SEQ, chunk (zero padded).
std::vector<Bytes> buildVlpPackets(Bytes cmd, devio::DeviceInterface iface, int payload);

// Reassembles the device's reply to one VLP command, exactly like the agent:
// one shared sequence counter, strictly in order, no length field.
class VlpReassembler {
public:
    enum class Result {
        Ignored,     // too short, or unexpected sequence number (dropped, no state change)
        Ack,         // ACK of a command packet that is not the last one
        Partial,     // response packet accepted, more to come
        Complete,    // response finished (END bit) — see response()
        Error        // HID++ error frame (byte 2 = 0xFF / 0x8F) — response() is the frame
    };

    explicit VlpReassembler(int commandPacketCount) : m_count(commandPacketCount) {}

    void markSent() { ++m_sent; }            // call after writing each command packet
    Result feed(const Bytes &pkt);
    const Bytes &response() const { return m_response; }
    int acked() const { return m_acked; }
    bool readyToSendMore(int window = 1) const {
        return m_sent < m_count && m_sent < m_acked + window;
    }

private:
    int m_count;
    int m_sent = 0;
    int m_acked = 0;
    bool m_complete = false;
    Bytes m_response;
};

// ---------------------------------------------------------------------------
// Battery (notes/14-core-battery-dfu.md)
// ---------------------------------------------------------------------------

struct UnifiedBatteryStatus {
    int percent = 0;
    int level = 0;            // 0 critical, 1 low, 2 good, 3 full
    int charging = 0;         // 1 = charging, 4 = error (agent drops the reading)
    int externalPower = 0;
    bool fastCharging = false;
    bool removable = false;
};

// 0x1004 function 1 response. Returns nothing if shorter than the version needs
// (4 bytes for v0-3, 5 for v4, 6 for v>=5) or if the charging status is 4 (error).
std::optional<UnifiedBatteryStatus> parseUnifiedBatteryStatus(const Bytes &r, int version);
// 0x1004 event 0 (masked bytes, no length/version check; level falls back to 3).
UnifiedBatteryStatus parseUnifiedBatteryEvent(const Bytes &r);
// The agent's level -> percent mapping: 15 / 30 / 50 / 100.
int unifiedBatteryLevelPercent(int level);

struct BatteryVoltage {
    int millivolts = 0;
    bool charging = false;
    bool full = false;
};
std::optional<BatteryVoltage> parseBatteryVoltage(const Bytes &r);   // 0x1001

// ---------------------------------------------------------------------------
// Backlight (notes/10-lighting-mapping.md §2)
// ---------------------------------------------------------------------------

const char *backlightEffectName(int v);   // 0..6, 255
const char *backlightModeName(int v);     // 0..4
// HID++ BacklightStatus -> FirmwareStatus name as the agent maps it.
const char *backlightStatusName(int v);

// 0x1982 GetBacklightConfig (function 0) response, decoded.
struct Backlight1982Config {
    bool enabled = false;
    uint8_t byte1 = 0;        // raw byte 1 (bits 0-1 preserved on write)
    bool powerSave = false;   // byte 1 bit 2
    int mode = 0;             // byte 1 bits 3-5 (BacklightMode)
    uint8_t options = 0;      // byte 2
    uint8_t effects = 0;      // byte 3
    int level = 0;            // byte 5
    std::array<uint16_t, 4> durations{}; // handsout, handsin, powered, notpowered (LE)
};
std::optional<Backlight1982Config> parseBacklight1982Config(const Bytes &r);
// 0x1982 SetBacklightConfig (function 1) request built read-modify-write from cfg.
// effect is only placed in byte 2 for backlight versions < 3 (0xFF = do not change).
Bytes encodeBacklight1982Config(const Backlight1982Config &cfg, int effect = 0xFF);

// 0x1983 SetBacklightConfig request: duration BE, byte 2 = enabled | preserved bits 1-2 | hand detection.
Bytes encodeBacklight1983Config(uint16_t duration, bool enabled, bool handDetection,
                                uint8_t currentByte2);

// ---------------------------------------------------------------------------
// Buttons (notes/11-buttons-mapping.md §2, §3.4)
// ---------------------------------------------------------------------------

// Mouse button number (Macro.Mouse.hid_usage) -> CID; 0 = no native CID (divert).
uint16_t mouseButtonCid(int buttonNumber);

enum class ReportingOp { Divert, Undivert, Remap };
struct ReportingArgs {
    uint16_t cid = 0;
    uint16_t target = 0;        // Remap only
    bool rawXyCapable = false;  // GetCtrlIdInfo byte 8 bit 0
    bool rawXy = false;         // Divert only
    bool rawWheel = false;      // Divert only
    bool analytics = false;     // agent analytics state == 2
};
// 0x1B04 function 3 SetCtrlIdReporting request: cid BE16, flags, remap BE16, flags2.
std::array<uint8_t, 6> setCtrlIdReporting(ReportingOp op, const ReportingArgs &a);

// ---------------------------------------------------------------------------
// Pointer speed and haptics (notes/12-pointer-mapping.md)
// ---------------------------------------------------------------------------

// round(pow(D, 1-|s|) * powf(E, |s|)), E = MIN for s<0 else MAX; s is clamped to [-1, 1].
int pointerSpeedValue(double s, int minV, int defV, int maxV);
// 0x2201 snapping to a stepped range.
int snapDpiToRange(int dpi, int minDpi, int steps);
// 0x2205 function 1 request (u16 BE).
std::array<uint8_t, 2> encodePointerScaling(int value);
// 0x2201 function 3 request: sensor 0, dpi BE16, dpiLevel (only for version >= 2).
Bytes encodeSensorDpi(int dpi, int dpiLevel, int featureVersion);

const char *hapticWaveformName(int id);
// 0x19B0 function 2 request.
std::array<uint8_t, 2> encodeHapticConfig(bool enabled, bool powerSave, int level);
// Capabilities bytes 4..7: big-endian bitmap, bit N = waveform id N.
bool hapticWaveformSupported(const Bytes &caps, int id);

} // namespace hidpp
