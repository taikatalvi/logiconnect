// Linux discovery: hidraw nodes found through sysfs.
#include "HidEnum.h"
#include "Hidraw.h"

namespace hid {

std::vector<HidDeviceInfo> enumerateDevices() {
    std::vector<HidDeviceInfo> out;
    for (const HidrawNode &n : enumerateHidpp()) {
        HidDeviceInfo d;
        d.key = n.devPath;
        d.paths = {n.devPath};
        d.bus = n.bus;
        d.vendor = n.vendor;
        d.product = n.product;
        d.name = n.name;
        d.receiver = n.bus == 0x0003 && isReceiverProduct(n.product);
        d.skip = isDjChildNode(n);
        d.kernelManagesHiRes = d.receiver || n.driver == "logitech-hidpp-device";
        d.reports = n.reports;
        out.push_back(std::move(d));
    }
    return out;
}

std::unique_ptr<HidIo> openDevice(const HidDeviceInfo &info, std::string *error) {
    return HidrawIo::open(info.key, error);
}

const char *discoveryBackend() { return "hidraw"; }

} // namespace hid
