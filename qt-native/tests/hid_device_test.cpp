// Drives HidppDevice against the simulated MX Anywhere 3S and MX Keys S
// (src/hid/SimDevice.h): feature discovery, identity, battery, DPI, SmartShift, wheel,
// hosts, buttons, keyboard backlight, Fn inversion, events.
#include "../src/hid/Actions.h"
#include "../src/hid/HidDescriptor.h"
#include "../src/hid/Hidpp.h"
#ifndef _WIN32
#include "../src/hid/Hidraw.h"
#endif
#include "../src/hid/SimDevice.h"
#include <cstdio>
#include <string>

using namespace hid;
static int g_failed = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); ++g_failed; } } while (0)

static void testDescriptor() {
    // Usage Page 0xFF43, Usage 0x0202, Collection, Report ID 0x11, ..., Report ID 0x12
    const Bytes d{0x06, 0x43, 0xFF, 0x0A, 0x02, 0x02, 0xA1, 0x01, 0x85, 0x11, 0x75, 0x08,
                  0x95, 0x13, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x09, 0x02, 0x81, 0x00, 0x85, 0x12,
                  0xC0, 0x05, 0x01, 0x85, 0x10};    // 0x10 here is on the generic desktop page
    const HidppReports r = scanHidppReports(d);
    CHECK(r.longReport && r.veryLongReport && !r.shortReport && r.any());
    CHECK(!scanHidppReports(Bytes{0x05, 0x01, 0x85, 0x02}).any());
}

static void testHidapiHelpers() {
    CHECK(hidppReportIdForUsage(0xFF00, 0x0001) == 0x10);
    CHECK(hidppReportIdForUsage(0xFF00, 0x0002) == 0x11);
    CHECK(hidppReportIdForUsage(0xFF43, 0x0202) == 0x11);
    CHECK(hidppReportIdForUsage(0xFF43, 0x0004) == 0x12);
    CHECK(hidppReportIdForUsage(0x0001, 0x0002) == 0);
    const std::string a = "\\\\?\\HID#VID_046D&PID_C548&MI_02&Col01#8&1b2c&0&0000#{4d1e55b2}";
    const std::string b = "\\\\?\\hid#vid_046d&pid_c548&mi_02&col02#8&1b2c&0&0001#{4d1e55b2}";
    const std::string c = "\\\\?\\hid#vid_046d&pid_c548&mi_01&col01#8&9f9f&0&0000#{4d1e55b2}";
    CHECK(hidCollectionGroupKey(a) == hidCollectionGroupKey(b));   // same interface
    CHECK(hidCollectionGroupKey(a) != hidCollectionGroupKey(c));   // other interface
    CHECK(hidCollectionGroupKey("DevSrvsID:4294970000") == "devsrvsid:4294970000");
}

#ifndef _WIN32
static void testUevent() {
    HidrawNode n;
    parseHidUevent("DRIVER=logitech-hidpp-device\nHID_ID=0005:0000046D:0000B037\n"
                   "HID_NAME=MX Anywhere 3S\nHID_UNIQ=aa:bb\n", n);
    CHECK(n.bus == 5 && n.vendor == 0x046D && n.product == 0xB037);
    CHECK(n.name == "MX Anywhere 3S" && n.driver == "logitech-hidpp-device" && !isDjChildNode(n));
    CHECK(isReceiverProduct(0xC548) && !isReceiverProduct(0xB037));
    // receiver child vs. its parents: USB interface "1-2:1.2", Bluetooth "uhid"
    CHECK(isHidDeviceName("0003:046D:C548.0003"));
    CHECK(!isHidDeviceName("1-2:1.2") && !isHidDeviceName("uhid"));
    HidrawNode child;
    child.driver = "logitech-hidpp-device";
    child.parentIsHid = true;
    CHECK(isDjChildNode(child));
}
#endif

static void testDevice() {
    auto sim = std::make_unique<SimMouse>();
    SimMouse *s = sim.get();
    auto node = std::make_shared<HidppNode>(std::move(sim), false, true);
    HidppDevice d(node, kDirectIndex);
    CHECK(d.ping() && d.protocolMajor == 4);
    CHECK(d.init());
    CHECK(d.name == "MX Anywhere 3S" && d.kind == 3);
    CHECK(d.unitId == "1A2B3C4D" && d.modelId == "B03700000000");
    CHECK(d.has(0x2201) && d.version(0x2201) == 2 && !d.has(0x2205));

    auto b = d.battery();
    CHECK(b && b->percent == 80 && b->level == 3);

    auto dpi = d.dpi();
    CHECK(dpi && dpi->min == 200 && dpi->max == 8000 && dpi->step == 50 && dpi->current == 1000);
    CHECK(d.setDpi(1637) && s->dpi() == 1650);
    CHECK(d.setDpi(99999) && s->dpi() == 8000);

    auto ss = d.smartShift();
    CHECK(ss && ss->ratchet && ss->threshold == 12);
    CHECK(d.setSmartShift(false, 30, 0) && s->ratchetMode() == 1 && s->threshold() == 30);

    auto w = d.wheel();
    CHECK(w && w->hiRes && !w->inverted && w->multiplier == 8);
    CHECK(d.setWheel(true, true) && s->wheelFlags() == 0x06);

    auto h = d.hosts();
    CHECK(h && h->count == 3 && h->current == 0);
    d.setHost(2);
    CHECK(s->host() == 2);

    auto ctrls = d.controls();
    CHECK(ctrls.size() == 7 && ctrls[3].cid == 0x0053 && ctrls[3].divertable() && ctrls[3].group == 1);

    hidpp::ReportingArgs a;
    a.cid = 0x0053;
    a.rawXyCapable = true;
    CHECK(d.setReporting(hidpp::ReportingOp::Divert, a));
    CHECK(s->reporting(0x0053).flags == 0x01);
    a.target = 0x0056;
    CHECK(d.setReporting(hidpp::ReportingOp::Remap, a));
    CHECK(s->reporting(0x0053).flags == 0x00 && s->reporting(0x0053).remap == 0x0056);

    // events: a diverted button press and a battery change
    s->pressButtons({0x0053});
    s->setBattery(42, true);
    auto evs = node->drainEvents();
    CHECK(evs.size() == 2);
    if (evs.size() == 2) {
        const DeviceEvent e1 = decodeEvent(d, evs[0]);
        CHECK(e1.kind == DeviceEvent::DivertedButtons && e1.pressed.size() == 1 && e1.pressed[0] == 0x0053);
        const DeviceEvent e2 = decodeEvent(d, evs[1]);
        CHECK(e2.kind == DeviceEvent::Battery && e2.battery.percent == 42 && e2.battery.charging == 1);
    }

    // gesture button: diverted with raw XY, movement arrives as signed deltas
    CHECK(ctrls.size() == 7 && ctrls[6].cid == 0x00C3 && ctrls[6].divertable() && ctrls[6].rawXy());
    hidpp::ReportingArgs g;
    g.cid = 0x00C3;
    g.rawXy = true;
    CHECK(d.setReporting(hidpp::ReportingOp::Divert, g));
    s->moveRawXY(-7, 300);
    evs = node->drainEvents();
    CHECK(evs.size() == 1);
    if (evs.size() == 1) {
        const DeviceEvent m = decodeEvent(d, evs[0]);
        CHECK(m.kind == DeviceEvent::RawXY && m.dx == -7 && m.dy == 300);
    }

    // unknown feature -> local error, no device traffic
    CHECK(d.call(0x1982, 0).error == ErrNoFeature);
}

static void testKeyboard1982() {
    auto sim = std::make_unique<SimKeyboard>(0x1982, 0x40A3);
    SimKeyboard *s = sim.get();
    auto node = std::make_shared<HidppNode>(std::move(sim), false, true);
    HidppDevice d(node, kDirectIndex);
    CHECK(d.ping() && d.init());
    CHECK(d.name == "MX Keys S" && d.kind == 0 && std::string(deviceKindName(d.kind)) == "keyboard");
    CHECK(d.unitId == "5E6F7081" && d.has(0x1982) && d.version(0x1982) == 3);

    auto b = d.backlight();
    CHECK(b && b->feature == 0x1982 && b->enabled && b->mode == 1 && b->level == 4 &&
          b->status == 2 && b->effect == 0 && !b->powerSave);
    CHECK(b && b->config.durations[0] == 300 && b->config.durations[1] == 600);

    CHECK(d.setBacklightEnabled(false) && !s->backlightEnabled());
    CHECK(s->backlightUndecodedBits() == 0x02);          // byte 1 bits 0-1 preserved
    b = d.backlight();
    CHECK(b && !b->enabled && b->level == 0);            // level reported 0 unless status 2
    CHECK(d.setBacklightEnabled(true) && s->backlightEnabled());
    CHECK(d.setBacklightLevel(3, 7) && s->backlightMode() == 3 && s->backlightLevel() == 7);
    CHECK(d.setBacklightLevel(-1, 2) && s->backlightMode() == 3 && s->backlightLevel() == 2);
    CHECK(d.setBacklightLevel(1, -1) && s->backlightMode() == 1 && s->backlightLevel() == 2);
    CHECK(d.setBacklightPowerSave(true) && s->powerSave() && s->backlightMode() == 1);
    CHECK(d.setBacklightEffect(2) && s->backlightEffect() == 2);   // version 3: function 3
    CHECK(!d.setBacklightDuration(10) && !d.setBacklightHandDetection(false));   // 0x1983 only
    CHECK(s->backlightUndecodedBits() == 0x02);

    auto f = d.fnInversion();
    CHECK(f && f->feature == 0x40A3 && !f->inverted && f->host == 0 && f->defaultState == 0);
    CHECK(d.setFnInversion(true) && s->fnInverted() && s->fnHost() == 0);
    f = d.fnInversion();
    CHECK(f && f->inverted);

    auto ctrls = d.controls();
    CHECK(ctrls.size() == 5 && ctrls[0].cid == 0x00E2 && ctrls[0].divertable());
    CHECK(std::string(controlName(0x00E2)) == "Backlight Down" && controlName(0x00C7) == nullptr);
    hidpp::ReportingArgs a;
    a.cid = 0x00C7;
    CHECK(d.setReporting(hidpp::ReportingOp::Divert, a) && s->reporting(0x00C7).flags == 0x01);

    // backlight keys on the keyboard change the level: event 0
    s->setBacklightLevelEvent(5);
    auto evs = node->drainEvents();
    CHECK(evs.size() == 1);
    if (evs.size() == 1) {
        const DeviceEvent e = decodeEvent(d, evs[0]);
        CHECK(e.kind == DeviceEvent::Backlight && e.level == 5 && e.status == 2);
    }
}

static void testKeyboard1983() {
    // older backlight version: the effect goes into SetBacklightConfig byte 2
    {
        auto sim = std::make_unique<SimKeyboard>(0x1982, 0x40A2, 2);
        SimKeyboard *s = sim.get();
        auto node = std::make_shared<HidppNode>(std::move(sim), false, true);
        HidppDevice d(node, kDirectIndex);
        CHECK(d.ping() && d.init());
        CHECK(d.setBacklightEffect(4) && s->backlightEffect() == 4 && s->backlightEnabled());
        auto f = d.fnInversion();
        CHECK(f && f->feature == 0x40A2 && !f->inverted && f->defaultState == 0);
        CHECK(d.setFnInversion(true) && s->fnInverted() && d.fnInversion()->inverted);
    }
    auto sim = std::make_unique<SimKeyboard>(0x1983, 0x40A0);
    SimKeyboard *s = sim.get();
    auto node = std::make_shared<HidppNode>(std::move(sim), false, true);
    HidppDevice d(node, kDirectIndex);
    CHECK(d.ping() && d.init());
    auto b = d.backlight();
    CHECK(b && b->feature == 0x1983 && b->enabled && b->duration == 300 && b->handDetection &&
          b->level == 4 && b->mode == -1);
    CHECK(d.setBacklightEnabled(false) && !s->backlightEnabled() && s->duration() == 300 &&
          s->handDetection() && s->backlightUndecodedBits() == 0x02);   // bits 1-2 preserved
    CHECK(d.setBacklightDuration(600) && s->duration() == 600 && !s->backlightEnabled());
    CHECK(d.setBacklightHandDetection(false) && !s->handDetection() && s->duration() == 600);
    CHECK(!d.setBacklightLevel(3, 5) && !d.setBacklightEffect(1));    // 0x1982 only

    auto f = d.fnInversion();
    CHECK(f && f->feature == 0x40A0 && !f->inverted);   // high nibble 0x30 ignored
    CHECK(d.setFnInversion(true) && s->fnInverted());
    f = d.fnInversion();
    CHECK(f && f->inverted);
}

static void testActions() {
    CHECK(findAction("Copy") && findAction("Copy")->keys.size() == 2);
    CHECK(findAction("Back")->nativeCid == 0x0053);
    CHECK(!findAction("No Such Action"));
    CHECK(allActionKeys().size() > 10);

    CHECK(findAction(kActionGestures) != nullptr);
    CHECK(classifyGesture(0, 0) == GestureDirection::Click);
    CHECK(classifyGesture(20, -30) == GestureDirection::Click);
    CHECK(classifyGesture(10, -120) == GestureDirection::Up);
    CHECK(classifyGesture(-5, 90) == GestureDirection::Down);
    CHECK(classifyGesture(-200, 60) == GestureDirection::Left);
    CHECK(classifyGesture(80, 79) == GestureDirection::Right);
    CHECK(std::string(gestureDirectionName(GestureDirection::Left)) == "left");
    CHECK(findAction(defaultGestureAction(GestureDirection::Down)) != nullptr);
}

int main() {
    testDescriptor();
    testHidapiHelpers();
#ifndef _WIN32
    testUevent();
#endif
    testDevice();
    testKeyboard1982();
    testKeyboard1983();
    testActions();
    if (g_failed) { std::printf("%d check(s) failed\n", g_failed); return 1; }
    std::printf("all checks passed\n");
    return 0;
}
