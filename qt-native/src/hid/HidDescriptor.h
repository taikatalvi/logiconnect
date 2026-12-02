#pragma once
// Minimal HID report descriptor scan: which HID++ reports an interface exposes.
#include "HidIo.h"
#include <string>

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

constexpr uint16_t kLogitechVendor = 0x046D;

// True for USB receivers (Unifying, Bolt, Nano, Lightspeed) whose paired devices are
// addressed by device index 1..6 instead of 0xFF.
bool isReceiverProduct(uint16_t product);

// HID++ report ID carried by a top-level collection (usage page / usage), 0 if none.
uint8_t hidppReportIdForUsage(uint16_t usagePage, uint16_t usage);
// Windows lists each top-level collection as its own path ("...&col02#8&1b2c&0&0001#...");
// this lower-cases and strips the collection number and the instance's last component so
// the collections of one interface group together.
std::string hidCollectionGroupKey(const std::string &path);

} // namespace hid
