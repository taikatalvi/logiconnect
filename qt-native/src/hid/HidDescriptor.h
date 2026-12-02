#pragma once
// Minimal HID report descriptor scan: which HID++ reports an interface exposes.
#include "HidIo.h"

namespace hid {

struct HidppReports {
    bool shortReport = false;    // 0x10, 7 bytes
    bool longReport = false;     // 0x11, 20 bytes
    bool veryLongReport = false; // 0x12, 64 bytes
    bool djReport = false;       // 0x20 / 0x21 (receiver DJ collection)
    bool any() const { return shortReport || longReport || veryLongReport; }
};

// Walks the short items of a report descriptor and records the report IDs that sit
// inside a vendor collection on usage page 0xFF00 (legacy HID++) or 0xFF43 (modern).
HidppReports scanHidppReports(const Bytes &descriptor);

} // namespace hid
