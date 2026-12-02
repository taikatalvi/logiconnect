#pragma once
// Simulated HID++ 2.0 devices behind a HidIo: an MX Anywhere 3S-like mouse and an
// MX Keys S-like keyboard. Used by the unit tests and by `hidagent --simulate` on
// machines without hidraw.
#include "HidIo.h"
#include <deque>
#include <map>
#include <string>

namespace hid {

// Shared part: root, feature set, identity, battery, Easy-Switch and 0x1B04 controls.
class SimDevice : public HidIo {
public:
    bool write(const Bytes &report) override;
    int read(Bytes &report, int timeoutMs) override;

    // test hooks
    void pressButtons(std::vector<uint16_t> cids);   // queues a 0x1B04 diverted-buttons event
    void moveRawXY(int dx, int dy);                  // queues a 0x1B04 raw XY event (event 1)
    void setBattery(int percent, bool charging);     // queues a 0x1004 event
    int host() const { return m_host; }
    struct Reporting { uint8_t flags = 0; uint16_t remap = 0; };
    Reporting reporting(uint16_t cid) const;

protected:
    struct Control { uint16_t cid, tid; uint8_t flags, group, gmask, xflags; };

    SimDevice(std::string name, uint8_t kind, std::vector<uint8_t> unitId,
              std::vector<uint8_t> modelId, std::vector<Control> controls);

    // Device-specific features. Returns false for an unknown feature.
    virtual bool handle(uint16_t feature, uint8_t rid, uint8_t feat, uint8_t fnSwid, uint8_t fn,
                        const uint8_t *p) = 0;
    virtual uint8_t featureVersion(uint16_t feature) const;

    void reply(uint8_t rid, uint8_t feat, uint8_t fnSwid, const Bytes &params);
    void error(uint8_t rid, uint8_t feat, uint8_t fnSwid, uint8_t code);
    uint8_t indexOf(uint16_t feature) const;

    std::vector<uint16_t> m_features;   // index -> feature ID

private:
    std::string m_name;
    uint8_t m_kind;
    std::vector<uint8_t> m_unitId, m_modelId;
    std::vector<Control> m_controls;
    std::deque<Bytes> m_out;
    int m_host = 0;
    int m_battery = 80;
    bool m_charging = false;
    std::map<uint16_t, Reporting> m_reporting;
};

class SimMouse : public SimDevice {
public:
    SimMouse();
    int dpi() const { return m_dpi; }
    uint8_t wheelFlags() const { return m_wheel; }
    uint8_t ratchetMode() const { return m_ratchet; }
    uint8_t threshold() const { return m_threshold; }

protected:
    bool handle(uint16_t feature, uint8_t rid, uint8_t feat, uint8_t fnSwid, uint8_t fn,
                const uint8_t *p) override;

private:
    int m_dpi = 1000;
    uint8_t m_wheel = 0x02;             // hi-res on
    uint8_t m_ratchet = 2, m_threshold = 12;
};

// Keyboard with one backlight feature (0x1982 or 0x1983) and one Fn inversion feature
// (0x40A0, 0x40A2 or 0x40A3; 0 = none).
class SimKeyboard : public SimDevice {
public:
    explicit SimKeyboard(uint16_t backlightFeature = 0x1982, uint16_t fnFeature = 0x40A3,
                         int backlightVersion = 3);

    // test hooks
    void setBacklightLevelEvent(int level);          // queues a backlight event 0 (status 2)
    bool backlightEnabled() const { return m_blEnabled; }
    int backlightMode() const { return m_blMode; }
    int backlightLevel() const { return m_blLevel; }
    int backlightEffect() const { return m_blEffect; }
    bool powerSave() const { return m_powerSave; }
    int duration() const { return m_duration; }
    bool handDetection() const { return m_handDetection; }
    uint8_t backlightUndecodedBits() const { return m_undecoded; }
    bool fnInverted() const { return m_fnInverted; }
    int fnHost() const { return m_fnHost; }

protected:
    bool handle(uint16_t feature, uint8_t rid, uint8_t feat, uint8_t fnSwid, uint8_t fn,
                const uint8_t *p) override;
    uint8_t featureVersion(uint16_t feature) const override;

private:
    int m_blVersion;
    bool m_blEnabled = true;
    int m_blMode = 1;                   // BLModeAutomatic
    int m_blLevel = 4;
    int m_blEffect = 0;
    bool m_powerSave = false;
    int m_duration = 300;               // 0x1983 hand-detection duration
    bool m_handDetection = true;
    uint8_t m_undecoded = 0x02;         // 0x1982 byte 1 bit 1 / 0x1983 byte 2 bit 1, must survive writes
    bool m_fnInverted = false;
    int m_fnHost = -1;                  // host index of the last 0x40A3 write
};

} // namespace hid
