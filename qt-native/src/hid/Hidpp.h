#pragma once
// HID++ 2.0 request/response on top of a HidIo, plus the device-level features the
// client configures (name, battery, DPI, SmartShift, wheel, Easy-Switch, buttons).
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

private:
    std::shared_ptr<HidppNode> m_node;
    uint8_t m_index;
    std::map<uint16_t, FeatureInfo> m_features;
    std::vector<Control> m_controls;
};

// Decoded asynchronous report from a device (swid 0).
struct DeviceEvent {
    enum Kind { None, Battery, DivertedButtons, WheelSwitch, Connection } kind = None;
    hidpp::UnifiedBatteryStatus battery;
    std::vector<uint16_t> pressed;   // DivertedButtons: control IDs currently held
    bool linkUp = false;             // Connection (receiver 0x41)
};
DeviceEvent decodeEvent(const HidppDevice &dev, const Bytes &report);

} // namespace hid
