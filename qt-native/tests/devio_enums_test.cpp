// Checks the transport enum tables and HID collection mapping against the values
// documented in notes/08-transport-enums.md.
#include "../src/DevioEnums.h"
#include <cstdio>
#include <cstring>

static int g_failed = 0;

static void checkStr(const char *got, const char *want, const char *what) {
    if (std::strcmp(got, want) != 0) {
        std::printf("FAIL %s: got \"%s\", want \"%s\"\n", what, got, want);
        ++g_failed;
    }
}

static void checkInt(long got, long want, const char *what) {
    if (got != want) {
        std::printf("FAIL %s: got %ld, want %ld\n", what, got, want);
        ++g_failed;
    }
}

int main() {
    using namespace devio;

    checkStr(busTypeName(0), "USB", "bus 0");
    checkStr(busTypeName(3), "BLE", "bus 3");
    checkStr(busTypeName(5), "Accessory", "bus 5");
    checkStr(busTypeName(6), "Unknown", "bus 6");
    checkStr(busTypeName(-1), "Unknown", "bus -1");

    checkStr(featureProtocolName(3), "HID++ 2.0", "proto 3");
    checkStr(featureProtocolName(5), "VLP", "proto 5");
    checkStr(featureProtocolName(0), "Unknown Feature Protocol", "proto 0");

    checkStr(transportProtocolName(2), "Centurion", "transport 2");
    checkStr(deviceInterfaceName(3), "ExtendedVLP", "iface 3");
    checkStr(protocolTypeName(16), "BlePro", "link 16");
    checkStr(protocolTypeName(12), "LightSpeed1", "link 12");
    checkStr(deviceTypeName(2), "Mouse", "type 2");
    checkStr(deviceTypeName(13), "Dial", "type 13");
    checkStr(deviceTypeName(14), "Unknown", "type 14");

    checkInt(isBluetoothBus(2) && isBluetoothBus(3) && isBluetoothBus(4), 1, "bt buses");
    checkInt(isBluetoothBus(1) || isBluetoothBus(0) || isBluetoothBus(5), 0, "non-bt buses");

    auto r = hidReportForUsage(kUsagePageModernHidPP, 0x04);
    checkInt(r.has_value(), 1, "ff43/04 present");
    if (r) {
        checkInt(r->reportId, 0x12, "ff43/04 report id");
        checkInt(r->maxPayload, 63, "ff43/04 payload");
        checkInt(int(r->iface), int(DeviceInterface::NotVLP), "ff43/04 iface");
    }
    r = hidReportForUsage(kUsagePageModernHidPP, 0x10);
    checkInt(r && r->iface == DeviceInterface::ExtendedVLP && r->reportId == 0, 1, "ff43/10");
    r = hidReportForUsage(kUsagePageLegacyHidPP, 0x02);
    checkInt(r && r->reportId == 0x11 && r->maxPayload == 19, 1, "ff00/02");
    checkInt(hidReportForUsage(kUsagePageLegacyHidPP, 0x04).has_value(), 0, "ff00/04 absent");
    checkInt(hidReportForUsage(0x0001, 0x02).has_value(), 0, "generic desktop absent");

    checkInt(reportIdForCommand(FeatureProtocol::HidPP20, 7), 0x10, "short cmd");
    checkInt(reportIdForCommand(FeatureProtocol::HidPP20, 8), 0x11, "long cmd");
    checkInt(reportIdForCommand(FeatureProtocol::VLP, 7), 0x13, "vlp cmd");
    checkInt(reportIdForCommand(FeatureProtocol::VLP, 7, DeviceInterface::ExtendedVLP), 0x14, "ext vlp cmd");

    if (g_failed) { std::printf("%d check(s) failed\n", g_failed); return 1; }
    std::printf("all checks passed\n");
    return 0;
}
