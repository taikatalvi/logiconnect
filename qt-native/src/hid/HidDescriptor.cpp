#include "HidDescriptor.h"

namespace hid {

HidppReports scanHidppReports(const Bytes &d) {
    HidppReports r;
    uint32_t usagePage = 0;
    size_t i = 0;
    while (i < d.size()) {
        const uint8_t prefix = d[i];
        if (prefix == 0xFE) {                       // long item: skip
            if (i + 1 >= d.size()) break;
            i += 3 + d[i + 1];
            continue;
        }
        const int sizeCode = prefix & 0x03;
        const size_t size = sizeCode == 3 ? 4 : size_t(sizeCode);
        if (i + 1 + size > d.size()) break;
        uint32_t value = 0;
        for (size_t k = 0; k < size; ++k) value |= uint32_t(d[i + 1 + k]) << (8 * k);
        const uint8_t tag = prefix & 0xFC;
        if (tag == 0x04) {                          // Usage Page (global)
            usagePage = value;
        } else if (tag == 0x84) {                   // Report ID (global)
            const bool vendor = usagePage == 0xFF00 || usagePage == 0xFF43;
            if (vendor && value == 0x10) r.shortReport = true;
            if (vendor && value == 0x11) r.longReport = true;
            if (vendor && value == 0x12) r.veryLongReport = true;
            if (value == 0x20 || value == 0x21) r.djReport = true;
        }
        i += 1 + size;
    }
    return r;
}

} // namespace hid
