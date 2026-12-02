#pragma once
// HID++ 2.0 request/response on top of a HidIo, plus the device-level features the
// client configures (name, battery, DPI, SmartShift, wheel, Easy-Switch, buttons,
// keyboard backlight, Fn inversion).
#include "../HidppCodec.h"
#include "HidIo.h"
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace hid {

constexpr uint8_t kDirectIndex = 0xFF;   // wired or Bluetooth device, not behind a receiver

enum : uint8_t {
    ErrNone = 0x00,
    ErrTimeout = 0xF0,      // no answer (local value, not a device error code)
    ErrIo = 0xF1,           // write failed or node gone
    ErrNoFeature = 0xF2,    // device lacks the feature (local)
    ErrUnreachable = 0x09,  // HID++ 1.0 "resource error": paired device is offline
};

struct Reply {
    uint8_t error = ErrTimeout;
    Bytes params;           // bytes after the 4-byte header
    bool ok() const { return error == ErrNone; }
};

// One opened HID interface (a receiver or a direct device). Several HidppDevice objects
// share a node when they sit behind the same receiver.
class HidppNode {
public:
    HidppNode(std::unique_ptr<HidIo> io, bool hasShort, bool hasLong);

    // HID++ 2.0 call: feature index, function 0..15. Unrelated reports read while
    // waiting are kept as events.
    Reply request(uint8_t devIndex, uint8_t featIndex, uint8_t function, const Bytes &params,
                  int timeoutMs = 2000);
    // HID++ 1.0 register access (receiver): subId 0x80/0x81 short, 0x82/0x83 long.
    Reply registerAccess(uint8_t devIndex, uint8_t subId, uint8_t reg, const Bytes &params,
                         int timeoutMs = 1000);

    // Reads whatever the device has queued without blocking and returns all events.
    std::deque<Bytes> drainEvents();
    bool alive() const { return m_alive; }
    // Reports read while waiting for a reply and not yet handed out by drainEvents().
    bool hasPending() const { return !m_events.empty(); }
    int fd() const { return m_io->fd(); }

private:
    Reply waitFor(uint8_t devIndex, uint8_t b2, uint8_t b3, bool hidpp10, int timeoutMs);
    uint8_t nextSwid();

    std::unique_ptr<HidIo> m_io;
    bool m_short, m_long;
    bool m_alive = true;
    uint8_t m_swid = 0x0B;
    std::deque<Bytes> m_events;
};

struct FeatureInfo {
    uint8_t index = 0;
    uint8_t type = 0;
    uint8_t version = 0;
};

struct DpiInfo {
    std::vector<int> levels;   // explicit list (empty when the device reports a range)
    int min = 0, max = 0, step = 0;
    int current = 0, def = 0;
};

struct SmartShiftState {
    bool tunable = false;      // 0x2111 with tunable torque
    bool ratchet = true;       // false = free spin
    int threshold = 0;         // auto-disengage threshold, 0xFF = always ratchet
    int torque = 0, defaultTorque = 0, maxForce = 0;
};

struct WheelState {
    bool diverted = false;
    bool hiRes = false;
    bool inverted = false;
    int multiplier = 1;
};

struct HostsState {
    int count = 0;
    int current = 0;           // 0-based
};

struct Control {
    uint16_t cid = 0;
    uint16_t tid = 0;
    uint8_t flags = 0;
    uint8_t pos = 0;
    uint8_t group = 0;
    uint8_t gmask = 0;
    uint8_t xflags = 0;
    bool divertable() const { return flags & 0x20; }
    bool reprogrammable() const { return flags & 0x10; }
    bool rawXy() const { return xflags & 0x01; }
};

// Keyboard backlight, from 0x1982 Backlight or 0x1983 KeyboardBacklight
// (notes/10-lighting-mapping.md §2). Fields a feature does not have stay at -1 / false.
struct BacklightState {
    uint16_t feature = 0;      // 0x1982 or 0x1983
    bool enabled = false;      // 0x1982 config byte 0 bit 0 / 0x1983 config byte 2 bit 0
    int level = -1;            // current level (GetBacklightInfo byte 1; 0 unless status is 2)
    int status = -1;           // GetBacklightInfo byte 2 (BacklightStatus)
    // 0x1982 only
    int mode = -1;             // BacklightMode (config byte 1 bits 3-5)
    int manualLevel = -1;      // config byte 5, meaningful in modes 3 and 4
    bool powerSave = false;    // config byte 1 bit 2
    int effect = -1;           // GetBacklightInfo byte 3 (BacklightEffect)
    hidpp::Backlight1982Config config;   // raw config, written back read-modify-write
    // 0x1983 only
    int duration = -1;         // hand-detection duration, u16 big-endian; unit not decoded
    bool handDetection = false; // config byte 2 bit 3
    uint8_t configByte2 = 0;   // raw byte 2 (bits 1-2 are undecoded and preserved)
};

// Global Fn inversion, from 0x40A0, 0x40A2 or 0x40A3. The notes name the state
// "Fn inversion" without saying which key row is primary when it is set.
struct FnInversionState {
    uint16_t feature = 0;
    bool inverted = false;
    int defaultState = -1;     // 0x40A2 / 0x40A3 only
    int host = -1;             // 0x40A3: host index the state belongs to
    int lock = -1;             // 0x40A3: lock byte (meaning not decoded)
};

// Device kinds from 0x0005 GetDeviceType.
const char *deviceKindName(int kind);   // "keyboard", "mouse", ...
// Human names for common control IDs (public HID++ naming).
const char *controlName(uint16_t cid);

class HidppDevice {
public:
    HidppDevice(std::shared_ptr<HidppNode> node, uint8_t index);

    // Root ping; true when a HID++ 2.0+ device answers.
    bool ping();
    // Reads the feature table and identity. Must succeed before anything else.
    bool init();

    uint8_t index() const { return m_index; }
    HidppNode &node() { return *m_node; }
    const std::shared_ptr<HidppNode> &nodePtr() const { return m_node; }
    bool has(uint16_t feature) const { return m_features.count(feature) != 0; }
    int version(uint16_t feature) const;
    uint8_t featureIndex(uint16_t feature) const;
    // Feature ID for an index seen in an event, 0 if unknown.
    uint16_t featureAt(uint8_t index) const;
    Reply call(uint16_t feature, uint8_t function, const Bytes &params = {});

    // identity (filled by init)
    std::string name;
    int kind = -1;
    std::string unitId;        // 8 hex chars from 0x0003, stable across connections
    std::string modelId;       // 12 hex chars from 0x0003
    int protocolMajor = 0, protocolMinor = 0;

    std::optional<hidpp::UnifiedBatteryStatus> battery();
    std::optional<DpiInfo> dpi();
    bool setDpi(int dpi);
    std::optional<int> pointerScaling();          // 0x2205
    bool setPointerScaling(int value);
    std::optional<SmartShiftState> smartShift();
    bool setSmartShift(bool ratchet, int threshold, int torque);
    std::optional<WheelState> wheel();
    bool setWheel(bool hiRes, bool inverted);
    std::optional<HostsState> hosts();
    bool setHost(int host);
    std::vector<Control> controls();
    bool setReporting(hidpp::ReportingOp op, const hidpp::ReportingArgs &args);

    // Keyboard backlight (0x1982, else 0x1983). Every write is read-modify-write.
    std::optional<BacklightState> backlight();
    bool setBacklightEnabled(bool on);
    // 0x1982 only. mode = BacklightMode 0..4; the level byte is only sent in modes 3 and 4.
    bool setBacklightLevel(int mode, int level);
    bool setBacklightPowerSave(bool on);
    // 0x1982 only: function 3 for feature version >= 3, else SetBacklightConfig byte 2.
    bool setBacklightEffect(int effect);
    // 0x1983 only.
    bool setBacklightDuration(int duration);
    bool setBacklightHandDetection(bool on);

    // Fn inversion (0x40A3, else 0x40A2, else 0x40A0).
    std::optional<FnInversionState> fnInversion();
    bool setFnInversion(bool inverted);

private:
    std::shared_ptr<HidppNode> m_node;
    uint8_t m_index;
    std::map<uint16_t, FeatureInfo> m_features;
    std::vector<Control> m_controls;
};

// Decoded asynchronous report from a device (swid 0).
struct DeviceEvent {
    enum Kind { None, Battery, DivertedButtons, WheelSwitch, Connection, Backlight, FnInversion,
                Reconfigure, RawXY } kind = None;   // Reconfigure: 0x1D4B, device asks for its settings again
    hidpp::UnifiedBatteryStatus battery;
    std::vector<uint16_t> pressed;   // DivertedButtons: control IDs currently held
    bool linkUp = false;             // Connection (receiver 0x41)
    int level = -1, status = -1;     // Backlight (0x1982 / 0x1983 event 0)
    bool fnInverted = false;         // FnInversion (0x40A3 report)
    int dx = 0, dy = 0;              // RawXY: movement while a raw-XY diverted control is held
};
DeviceEvent decodeEvent(const HidppDevice &dev, const Bytes &report);

} // namespace hid
