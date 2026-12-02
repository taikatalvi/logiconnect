#pragma once
// Transport-level enums of the Logi agent's device I/O layer, and the HID
// collection -> report ID -> interface mapping it applies on macOS.
// Values and names: see notes/08-transport-enums.md.
#include <cstdint>
#include <optional>

namespace devio {

enum class BusType : int {
    USB = 0, Unifying = 1, Bluetooth = 2, BLE = 3, BLEpp = 4, Accessory = 5
};

enum class FeatureProtocol : int {
    Combined = 1, HidPP10 = 2, HidPP20 = 3, CenturionPP = 4, VLP = 5
};

enum class TransportProtocol : int { Unknown = 0, HidPP = 1, Centurion = 2 };

enum class DeviceInterface : int { NotVLP = 1, NormalVLP = 2, ExtendedVLP = 3 };

// Radio link of a receiver-attached device.
enum class ProtocolType : int {
    Bluetooth = 1, TwentySevenMhz, Quad, EQuad, DfuLite, EQuadLite, EQuadHighReportRate,
    EQuadGamepad, Gothard, DaggerRom, UnifyingV2, LightSpeed1, LightSpeed2,
    LightSpeed2LLPM, LightSpeed2CA, BlePro
};

enum class DeviceType : int {
    Keyboard = 1, Mouse, Numpad, Presenter, SpeakerPhone, Unknown, RemoteControl,
    Trackball, Touchpad, Tablet, Gamepad, Joystick, Dial
};

// Names exactly as the agent prints them; out-of-range values give "Unknown"
// ("Unknown Feature Protocol" for FeatureProtocol), like the agent does.
const char *busTypeName(int v);
const char *featureProtocolName(int v);
const char *transportProtocolName(int v);
const char *deviceInterfaceName(int v);
const char *protocolTypeName(int v);
const char *deviceTypeName(int v);

// True for the buses that go over a Bluetooth radio (Classic, BLE, BLEpp).
bool isBluetoothBus(int busType);

// Vendor HID usage pages that carry HID++.
constexpr uint16_t kUsagePageLegacyHidPP = 0xFF00;
constexpr uint16_t kUsagePageModernHidPP = 0xFF43;

struct HidReport {
    uint8_t reportId;          // 0 = take it from the HID descriptor (VLP collections)
    uint16_t maxPayload;       // 0 = take it from the HID descriptor
    DeviceInterface iface;
};

// Report carried by a HID++ collection, as MacOSDevice::getHidProperties decides it.
// Returns nothing for collections that are not HID++.
std::optional<HidReport> hidReportForUsage(uint16_t usagePage, uint16_t usage);

// Report ID used for an outgoing feature command: VLP features use 0x13 on a
// NormalVLP interface and 0x14 on an ExtendedVLP one; the rest use 0x10 and switch
// to 0x11 once the packet is longer than 7 bytes.
uint8_t reportIdForCommand(FeatureProtocol proto, int packetLength,
                           DeviceInterface vlpIface = DeviceInterface::NormalVLP);

} // namespace devio
