#pragma once
// Platform-neutral device discovery. Linux uses hidraw + sysfs (Hidraw.h); macOS and
// Windows use hidapi (HidEnumHidapi.cpp). Without either, nothing is found.
#include "HidDescriptor.h"
#include "HidIo.h"
#include <memory>
#include <string>

namespace hid {

struct HidDeviceInfo {
    std::string key;                 // stable name of the interface (device path)
    std::vector<std::string> paths;  // hidapi: one path per top-level collection
    int bus = 0;                     // 0x0003 USB, 0x0005 Bluetooth, 0 unknown
    uint16_t vendor = 0;
    uint16_t product = 0;
    std::string name;
    bool receiver = false;           // address paired devices by index 1..6
    bool skip = false;               // reachable through another node (Linux DJ child)
    // Linux: the kernel's hid-logitech-hidpp driver owns the device and sets hi-res
    // scrolling itself (and scales wheel input to match), so leave that bit alone
    bool kernelManagesHiRes = false;
    HidppReports reports;
};

// Logitech interfaces that expose HID++ reports.
std::vector<HidDeviceInfo> enumerateDevices();
std::unique_ptr<HidIo> openDevice(const HidDeviceInfo &info, std::string *error);
// Name of the discovery backend ("hidraw", "hidapi", "none").
const char *discoveryBackend();

} // namespace hid
