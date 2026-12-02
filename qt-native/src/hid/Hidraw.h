#pragma once
// Linux hidraw access: enumeration through sysfs and a HidIo on /dev/hidrawN.
// Only POSIX calls are used, so this compiles on any Unix; enumerate() finds nothing
// where /sys/class/hidraw does not exist.
#include "HidDescriptor.h"
#include "HidIo.h"
#include <memory>
#include <string>

namespace hid {

struct HidrawNode {
    std::string devPath;      // /dev/hidrawN
    std::string sysName;      // hidrawN
    int bus = 0;              // 0x0003 USB, 0x0005 Bluetooth
    uint16_t vendor = 0;
    uint16_t product = 0;
    std::string name;         // HID_NAME
    std::string phys;         // HID_PHYS
    std::string uniq;         // HID_UNIQ
    std::string driver;       // bound HID driver (logitech-djreceiver, logitech-hidpp-device, ...)
    bool parentIsHid = false; // the HID device hangs off another HID device (receiver child)
    HidppReports reports;
};

// All Logitech hidraw nodes that expose HID++ reports.
std::vector<HidrawNode> enumerateHidpp(const std::string &sysRoot = "/sys/class/hidraw");

// Nodes the kernel creates for each device paired to a receiver; they are reached through
// the receiver node instead.
bool isDjChildNode(const HidrawNode &n);

// True for sysfs HID device names "BBBB:VVVV:PPPP.NNNN" (e.g. "0003:046D:C548.0003").
bool isHidDeviceName(const std::string &name);

// Parses a uevent body ("KEY=value" lines) into the node's identity fields.
void parseHidUevent(const std::string &text, HidrawNode &n);

class HidrawIo : public HidIo {
public:
    static std::unique_ptr<HidrawIo> open(const std::string &devPath, std::string *error = nullptr);
    ~HidrawIo() override;
    bool write(const Bytes &report) override;
    int read(Bytes &report, int timeoutMs) override;
    int fd() const override { return m_fd; }

private:
    explicit HidrawIo(int fd) : m_fd(fd) {}
    int m_fd = -1;
};

} // namespace hid
