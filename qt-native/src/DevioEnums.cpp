#include "DevioEnums.h"

namespace devio {

template <int N>
static const char *pick(const char *const (&table)[N], int v, int base, const char *fallback) {
    const int i = v - base;
    return (i >= 0 && i < N) ? table[i] : fallback;
}

const char *busTypeName(int v) {
    static const char *const t[] = {"USB", "Unifying", "Bluetooth", "BLE", "BLEpp", "Accessory"};
    return pick(t, v, 0, "Unknown");
}

const char *featureProtocolName(int v) {
    static const char *const t[] = {"Combined", "HID++ 1.0", "HID++ 2.0", "Centurion++", "VLP"};
    return pick(t, v, 1, "Unknown Feature Protocol");
}

const char *transportProtocolName(int v) {
    static const char *const t[] = {"Unknown", "HID++", "Centurion"};
    return pick(t, v, 0, "Unknown");
}

const char *deviceInterfaceName(int v) {
    static const char *const t[] = {"NotVLP", "NormalVLP", "ExtendedVLP"};
    return pick(t, v, 1, "Unknown");
}

const char *protocolTypeName(int v) {
    static const char *const t[] = {
        "Bluetooth", "TwentySevenMhz", "Quad", "EQuad", "DfuLite", "EQuadLite",
        "EQuadHighReportRate", "EQuadGamepad", "Gothard", "DaggerRom", "UnifyingV2",
        "LightSpeed1", "LightSpeed2", "LightSpeed2LLPM", "LightSpeed2CA", "BlePro"};
    return pick(t, v, 1, "Unknown");
}

const char *deviceTypeName(int v) {
    static const char *const t[] = {
        "Keyboard", "Mouse", "Numpad", "Presenter", "SpeakerPhone", "Unknown",
        "RemoteControl", "Trackball", "Touchpad", "Tablet", "Gamepad", "Joystick", "Dial"};
    return pick(t, v, 1, "Unknown");
}

bool isBluetoothBus(int busType) {
    return busType == int(BusType::Bluetooth) || busType == int(BusType::BLE)
        || busType == int(BusType::BLEpp);
}

std::optional<HidReport> hidReportForUsage(uint16_t usagePage, uint16_t usage) {
    if (usagePage == kUsagePageLegacyHidPP) {
        if (usage == 0x01) return HidReport{0x10, 6, DeviceInterface::NotVLP};
        if (usage == 0x02) return HidReport{0x11, 19, DeviceInterface::NotVLP};
        return std::nullopt;
    }
    if (usagePage == kUsagePageModernHidPP) {
        switch (usage) {
        case 0x01: return HidReport{0x10, 6, DeviceInterface::NotVLP};
        case 0x02: return HidReport{0x11, 19, DeviceInterface::NotVLP};
        case 0x04: return HidReport{0x12, 63, DeviceInterface::NotVLP};
        case 0x08: return HidReport{0, 0, DeviceInterface::NormalVLP};
        case 0x10: return HidReport{0, 0, DeviceInterface::ExtendedVLP};
        default: return std::nullopt;
        }
    }
    return std::nullopt;
}

uint8_t reportIdForCommand(FeatureProtocol proto, int packetLength, DeviceInterface vlpIface) {
    if (proto == FeatureProtocol::VLP)
        return vlpIface == DeviceInterface::ExtendedVLP ? 0x14 : 0x13;
    return packetLength > 7 ? 0x11 : 0x10;
}

} // namespace devio
