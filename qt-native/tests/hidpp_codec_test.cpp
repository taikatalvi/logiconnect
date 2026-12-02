// Checks the HID++ codecs against the behaviour documented in notes/09..14.
#include "../src/HidppCodec.h"
#include <cstdio>
#include <cstring>

using namespace hidpp;
static int g_failed = 0;

#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); ++g_failed; } } while (0)

static void testVlp() {
    // 4-byte header + 60 bytes of params, NormalVLP payload 31 -> chunk 27 -> 3 packets
    Bytes cmd{0x11, 0xFF, 0x05, 0x1A};
    for (int i = 0; i < 60; ++i) cmd.push_back(uint8_t(i + 1));
    auto pk = buildVlpPackets(cmd, devio::DeviceInterface::NormalVLP, 31);
    CHECK(pk.size() == 3);
    CHECK(pk[0].size() == 32 && pk[0][0] == 0x13 && pk[0][1] == 0xFF && pk[0][3] == 0x1A);
    CHECK(pk[0][4] == 0xA0);              // BEGIN | ACK
    CHECK(pk[1][4] == 0x21);              // #1 | ACK
    CHECK(pk[2][4] == 0x62);              // #2 | END | ACK
    CHECK(pk[0][5] == 1 && pk[1][5] == 28 && pk[2][5] == 55);
    CHECK(pk[2][5 + 5] == 60 && pk[2][5 + 6] == 0);   // last chunk zero padded

    auto ext = buildVlpPackets(cmd, devio::DeviceInterface::ExtendedVLP, 4094);
    CHECK(ext.size() == 1 && ext[0][0] == 0x14 && ext[0][4] == 0xE0);

    // device ACKs packets 0,1 with 0xE0|n, then replies (seq 0x80|2), then continuation #3 with END
    VlpReassembler r(3);
    r.markSent();
    CHECK(r.feed(Bytes{0x13, 0xFF, 0x05, 0x1A, 0xE0}) == VlpReassembler::Result::Ack);
    CHECK(r.readyToSendMore());
    r.markSent();
    CHECK(r.feed(Bytes{0x13, 0xFF, 0x05, 0x1A, 0x05}) == VlpReassembler::Result::Ignored); // wrong SEQN
    CHECK(r.feed(Bytes{0x13, 0xFF, 0x05, 0x1A, 0xE1}) == VlpReassembler::Result::Ack);
    r.markSent();
    CHECK(r.feed(Bytes{0x13, 0xFF, 0x05, 0x1A, 0x82, 0xAA, 0xBB}) == VlpReassembler::Result::Partial);
    CHECK(r.feed(Bytes{0x13, 0xFF, 0x05, 0x1A, 0x43, 0xCC}) == VlpReassembler::Result::Complete);
    const Bytes want{0x13, 0xFF, 0x05, 0x1A, 0xAA, 0xBB, 0xCC};
    CHECK(r.response() == want);

    VlpReassembler e(1);
    e.markSent();
    CHECK(e.feed(Bytes{0x13, 0xFF, 0xFF, 0x05, 0x1A, 0x02}) == VlpReassembler::Result::Error);
}

static void testBattery() {
    auto s = parseUnifiedBatteryStatus(Bytes{62, 0x04, 1, 1}, 3);
    CHECK(s && s->percent == 62 && s->level == 2 && s->charging == 1);
    CHECK(!parseUnifiedBatteryStatus(Bytes{62, 0x04, 1, 1}, 4));        // v4 needs 5 bytes
    CHECK(!parseUnifiedBatteryStatus(Bytes{62, 0x04, 4, 0, 0, 0}, 5));  // charging error dropped
    auto v5 = parseUnifiedBatteryStatus(Bytes{90, 0x08, 0, 0, 1, 1}, 5);
    CHECK(v5 && v5->level == 3 && v5->fastCharging && v5->removable);
    auto ev = parseUnifiedBatteryEvent(Bytes{10, 0x00, 0x09, 0x0F, 0x03, 0x02});
    CHECK(ev.level == 3 && ev.charging == 1 && ev.externalPower == 7 && ev.fastCharging && !ev.removable);
    CHECK(unifiedBatteryLevelPercent(0) == 15 && unifiedBatteryLevelPercent(3) == 100);
    auto bv = parseBatteryVoltage(Bytes{0x0F, 0xA0, 0x81});
    CHECK(bv && bv->millivolts == 4000 && bv->charging && bv->full);
}

static void testBacklight() {
    CHECK(std::strcmp(backlightEffectName(2), "BreathingLightEffect") == 0);
    CHECK(std::strcmp(backlightEffectName(255), "DoNotChangeTheCurrentEffect") == 0);
    CHECK(std::strcmp(backlightStatusName(2), "ENABLED") == 0);
    CHECK(std::strcmp(backlightStatusName(0), "SETTING_DISABLED") == 0);

    Bytes resp{0x01, 0x1B, 0x07, 0x7F, 0x00, 0x40, 0x10, 0x00, 0x20, 0x00, 0x30, 0x00, 0x40, 0x01};
    auto c = parseBacklight1982Config(resp);
    CHECK(c && c->enabled && c->powerSave == false && c->mode == 3 && c->level == 0x40);
    CHECK(c->durations[0] == 0x0010 && c->durations[3] == 0x0140);
    c->powerSave = true;
    Bytes q = encodeBacklight1982Config(*c);
    const Bytes wantQ{0x01, 0x1F, 0xFF, 0x40, 0x10, 0x00, 0x20, 0x00, 0x30, 0x00, 0x40, 0x01};
    CHECK(q == wantQ);
    c->mode = 1;
    CHECK(encodeBacklight1982Config(*c)[3] == 0);   // level only written in modes 3/4

    const Bytes w1983{0x01, 0x2C, 0x0F};
    CHECK(encodeBacklight1983Config(300, true, true, 0xF6) == w1983);
}

static void testButtons() {
    CHECK(mouseButtonCid(1) == 0x50 && mouseButtonCid(5) == 0x56 && mouseButtonCid(25) == 0xC4);
    CHECK(mouseButtonCid(26) == 0 && mouseButtonCid(-1) == 0);

    ReportingArgs a; a.cid = 0x00C3;
    auto d = setCtrlIdReporting(ReportingOp::Divert, a);
    CHECK(d[0] == 0x00 && d[1] == 0xC3 && d[2] == 0x03 && d[3] == 0x00 && d[4] == 0xC3 && d[5] == 0x08);
    a.rawXy = true; a.rawWheel = true; a.analytics = true;
    d = setCtrlIdReporting(ReportingOp::Divert, a);
    CHECK(d[2] == 0x33 && d[5] == 0x0F);
    ReportingArgs u; u.cid = 0x0052; u.rawXyCapable = true; u.analytics = true;
    d = setCtrlIdReporting(ReportingOp::Undivert, u);
    CHECK(d[2] == 0x22 && d[5] == 0x0B && d[4] == 0x52);
    ReportingArgs m; m.cid = 0x0053; m.target = 0x0056;
    d = setCtrlIdReporting(ReportingOp::Remap, m);
    CHECK(d[2] == 0x02 && d[3] == 0x00 && d[4] == 0x56 && d[5] == 0x08);
}

static void testPointerHaptics() {
    CHECK(pointerSpeedValue(0.0, 32, 256, 768) == 256);
    CHECK(pointerSpeedValue(1.0, 32, 256, 768) == 768);
    CHECK(pointerSpeedValue(-1.0, 32, 256, 768) == 32);
    CHECK(pointerSpeedValue(0.5, 32, 256, 768) == 443);     // example from the note
    auto p = encodePointerScaling(443);
    CHECK(p[0] == 0x01 && p[1] == 0xBB);
    CHECK(snapDpiToRange(1037, 200, 50) == 1050);
    CHECK(snapDpiToRange(1024, 200, 50) == 1000);
    const Bytes dpi2{0x00, 0x03, 0xE8, 0x02};
    CHECK(encodeSensorDpi(1000, 2, 2) == dpi2);
    CHECK(encodeSensorDpi(1000, 2, 1).size() == 3);

    CHECK(std::strcmp(hapticWaveformName(8), "SQUARE") == 0);
    CHECK(std::strcmp(hapticWaveformName(27), "") == 0);
    auto h = encodeHapticConfig(true, true, 75);
    CHECK(h[0] == 0x03 && h[1] == 75);
    const Bytes caps{0, 0, 1, 0, 0x08, 0x00, 0x01, 0x01};   // bits 0, 8, 27
    CHECK(hapticWaveformSupported(caps, 0) && hapticWaveformSupported(caps, 8));
    CHECK(hapticWaveformSupported(caps, 27) && !hapticWaveformSupported(caps, 1));
}

int main() {
    testVlp();
    testBattery();
    testBacklight();
    testButtons();
    testPointerHaptics();
    if (g_failed) { std::printf("%d check(s) failed\n", g_failed); return 1; }
    std::printf("all checks passed\n");
    return 0;
}
