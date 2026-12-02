// Fallback when neither hidraw nor hidapi is available: no devices (--simulate still works).
#include "HidEnum.h"

namespace hid {

std::vector<HidDeviceInfo> enumerateDevices() { return {}; }

std::unique_ptr<HidIo> openDevice(const HidDeviceInfo &, std::string *error) {
    if (error) *error = "no HID backend in this build";
    return nullptr;
}

const char *discoveryBackend() { return "none"; }

} // namespace hid
