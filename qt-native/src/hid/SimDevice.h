#pragma once
// A simulated HID++ 2.0 mouse (MX Anywhere 3S-like feature set) behind a HidIo.
// Used by the unit tests and by `hidagent --simulate` on machines without hidraw.
#include "HidIo.h"
#include <deque>
#include <map>

namespace hid {

class SimMouse : public HidIo {
public:
    SimMouse();
    bool write(const Bytes &report) override;
    int read(Bytes &report, int timeoutMs) override;

    // test hooks
    void pressButtons(std::vector<uint16_t> cids);   // queues a 0x1B04 diverted-buttons event
    void setBattery(int percent, bool charging);     // queues a 0x1004 event
    int dpi() const { return m_dpi; }
    uint8_t wheelFlags() const { return m_wheel; }
    int host() const { return m_host; }
    uint8_t ratchetMode() const { return m_ratchet; }
    uint8_t threshold() const { return m_threshold; }
    struct Reporting { uint8_t flags = 0; uint16_t remap = 0; };
    Reporting reporting(uint16_t cid) const;

private:
    void reply(uint8_t rid, uint8_t feat, uint8_t fnSwid, const Bytes &params);
    void error(uint8_t rid, uint8_t feat, uint8_t fnSwid, uint8_t code);
    uint8_t indexOf(uint16_t feature) const;

    std::vector<uint16_t> m_features;   // index -> feature ID
    std::deque<Bytes> m_out;
    int m_dpi = 1000;
    uint8_t m_wheel = 0x02;             // hi-res on
    uint8_t m_ratchet = 2, m_threshold = 12;
    int m_host = 0;
    int m_battery = 80;
    bool m_charging = false;
    std::map<uint16_t, Reporting> m_reporting;
};

} // namespace hid
