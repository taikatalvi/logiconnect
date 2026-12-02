#pragma once
// Byte-level access to one HID interface. The real implementation is a Linux hidraw
// node (Hidraw.h); tests and the --simulate mode use SimDevice.h instead.
#include <cstdint>
#include <vector>

namespace hid {

using Bytes = std::vector<uint8_t>;

class HidIo {
public:
    virtual ~HidIo() = default;
    // Writes one output report; byte 0 is the report ID.
    virtual bool write(const Bytes &report) = 0;
    // Reads one input report (byte 0 = report ID). Returns 1 when a report was read,
    // 0 on timeout, -1 when the device is gone.
    virtual int read(Bytes &report, int timeoutMs) = 0;
    // File descriptor to watch for readability, or -1 when there is none.
    virtual int fd() const { return -1; }
};

} // namespace hid
