#include "HidDescriptor.h"
#include "../DevioEnums.h"
#include <cctype>
#include <algorithm>
#include <iterator>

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

bool isReceiverProduct(uint16_t p) {
    static const uint16_t ids[] = {
        0xC52B, 0xC532,                         // Unifying
        0xC548,                                 // Bolt
        0xC52F, 0xC526, 0xC52E, 0xC531, 0xC534, // Nano
        0xC539, 0xC53A, 0xC53F, 0xC541, 0xC545, 0xC547, // Lightspeed
    };
    return std::find(std::begin(ids), std::end(ids), p) != std::end(ids);
}

uint8_t hidppReportIdForUsage(uint16_t page, uint16_t usage) {
    if (page == 0xFF00) return usage == 0x0001 ? 0x10 : usage == 0x0002 ? 0x11 : 0;
    if (page == 0xFF43) {
        if (auto r = devio::hidReportForUsage(page, usage & 0xFF); r && r->reportId) return r->reportId;
        return 0x11;   // Bluetooth devices (e.g. usage 0x0202): long reports
    }
    return 0;
}

std::string hidCollectionGroupKey(const std::string &path) {
    std::string s = path;
    for (char &c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    const auto pos = s.find("&col");
    if (pos == std::string::npos) return s;
    size_t end = pos + 4;
    while (end < s.size() && std::isxdigit(static_cast<unsigned char>(s[end]))) ++end;
    s.erase(pos, end - pos);
    // the instance ID after the next '#' ends in the collection number ("8&1b2c&0&0001")
    const auto inst = s.find('#', pos);
    if (inst != std::string::npos) {
        const auto instEnd = s.find('#', inst + 1);
        const auto amp = s.rfind('&', instEnd == std::string::npos ? s.size() : instEnd);
        if (amp != std::string::npos && amp > inst)
            s.erase(amp, (instEnd == std::string::npos ? s.size() : instEnd) - amp);
    }
    return s;
}

} // namespace hid
