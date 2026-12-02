// macOS / Windows discovery through hidapi.
//
// Windows exposes every top-level collection as its own device path ("...&col01",
// "...&col02"), so HID++ short (0x10) and long (0x11) reports go through different
// handles. macOS reports one path per device. Entries are therefore grouped by path with
// the collection suffix removed, and one HidIo routes each report ID to its handle.
#include "HidEnum.h"
#include <algorithm>
#include <chrono>
#include <cwchar>
#include <map>

#include <hidapi.h>
#ifdef __APPLE__
#include <hidapi_darwin.h>
#endif

namespace hid {

namespace {

std::string narrow(const wchar_t *w) {
    std::string s;
    if (!w) return s;
    for (; *w; ++w) s.push_back(*w < 0x80 ? char(*w) : '?');
    return s;
}

struct Collection {
    std::string path;
    uint8_t reportId;
};

void ensureInit() {
    static bool done = false;
    if (!done) {
        hid_init();
#ifdef __APPLE__
        // hid_init() turns on exclusive (seize) opens on macOS. Seizing a Bluetooth mouse
        // cuts the system off from its pointer, and seizing a receiver locks out other
        // software, so open devices shared.
        hid_darwin_set_open_exclusive(0);
#endif
        done = true;
    }
}

class HidapiIo : public HidIo {
public:
    ~HidapiIo() override {
        for (auto &h : m_handles) hid_close(h.dev);
    }
    bool add(const std::string &path, uint8_t reportId, std::string *error) {
        for (auto &h : m_handles)
            if (h.path == path) {
                h.reportIds.push_back(reportId);
                return true;
            }
        hid_device *dev = hid_open_path(path.c_str());
        if (!dev) {
            if (error) *error = narrow(hid_error(nullptr));
            return false;
        }
        hid_set_nonblocking(dev, 1);
        m_handles.push_back(Handle{path, dev, {reportId}});
        return true;
    }
    bool empty() const { return m_handles.empty(); }

    bool write(const Bytes &report) override {
        if (report.empty() || m_handles.empty()) return false;
        hid_device *dev = m_handles.front().dev;
        for (auto &h : m_handles)
            if (std::find(h.reportIds.begin(), h.reportIds.end(), report[0]) != h.reportIds.end())
                dev = h.dev;
        const int n = hid_write(dev, report.data(), report.size());
        // Windows pads to the collection's longest output report and returns that size;
        // hidapi 0.14 also returns -1 without an error when WriteFile completes at once
        if (n >= int(report.size())) return true;
        const wchar_t *err = hid_error(dev);
        return n < 0 && err && std::wcscmp(err, L"Success") == 0;
    }

    int read(Bytes &report, int timeoutMs) override {
        using Clock = std::chrono::steady_clock;
        const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
        unsigned char buf[128];
        for (;;) {
            for (size_t k = 0; k < m_handles.size(); ++k) {
                Handle &h = m_handles[(m_next + k) % m_handles.size()];
                const int n = hid_read(h.dev, buf, sizeof(buf));
                if (n < 0) return -1;
                if (n > 0) {
                    m_next = (m_next + k + 1) % m_handles.size();
                    report.assign(buf, buf + n);
                    return 1;
                }
            }
            const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                                  deadline - Clock::now()).count();
            if (left <= 0) return 0;
            // block briefly so the loop does not spin; most HID++ 2.0 replies are long
            // reports, so wait on the handle that receives them
            const int n = hid_read_timeout(waitHandle(), buf, sizeof(buf),
                                           int(std::min<long long>(left, 5)));
            if (n < 0) return -1;
            if (n > 0) {
                report.assign(buf, buf + n);
                return 1;
            }
        }
    }

private:
    hid_device *waitHandle() const {
        for (const auto &h : m_handles)
            if (std::find(h.reportIds.begin(), h.reportIds.end(), uint8_t(0x11)) != h.reportIds.end())
                return h.dev;
        return m_handles.front().dev;
    }
    struct Handle {
        std::string path;
        hid_device *dev;
        std::vector<uint8_t> reportIds;
    };
    std::vector<Handle> m_handles;
    size_t m_next = 0;
};

std::map<std::string, std::vector<Collection>> g_collections;   // key -> collections

} // namespace

std::vector<HidDeviceInfo> enumerateDevices() {
    ensureInit();
    std::map<std::string, HidDeviceInfo> groups;
    std::map<std::string, std::vector<Collection>> cols;
    hid_device_info *list = hid_enumerate(kLogitechVendor, 0);
    for (hid_device_info *e = list; e; e = e->next) {
        const uint8_t rid = hidppReportIdForUsage(e->usage_page, e->usage);
        if (!rid) continue;
        const std::string key = hidCollectionGroupKey(e->path);
        HidDeviceInfo &d = groups[key];
        if (d.key.empty()) {
            d.key = key;
            d.vendor = e->vendor_id;
            d.product = e->product_id;
            d.name = narrow(e->product_string);
#if defined(HID_API_VERSION) && HID_API_VERSION >= HID_API_MAKE_VERSION(0, 13, 0)
            d.bus = e->bus_type == HID_API_BUS_BLUETOOTH ? 0x0005
                  : e->bus_type == HID_API_BUS_USB      ? 0x0003 : 0;
#endif
            if (d.bus == 0) d.bus = (d.product >= 0xB000 && d.product < 0xC000) ? 0x0005 : 0x0003;
            d.receiver = d.bus == 0x0003 && isReceiverProduct(d.product);
        }
        if (std::find(d.paths.begin(), d.paths.end(), std::string(e->path)) == d.paths.end())
            d.paths.push_back(e->path);
        if (rid == 0x10) d.reports.shortReport = true;
        if (rid == 0x11) d.reports.longReport = true;
        if (rid == 0x12) d.reports.veryLongReport = true;
        cols[key].push_back(Collection{e->path, rid});
    }
    hid_free_enumeration(list);

    std::vector<HidDeviceInfo> out;
    // hidapi lists one entry per usage pair (macOS: all with the same path), so the
    // reports a device really has are known; HidppNode falls back to short reports when
    // there is no long one.
    for (auto &kv : groups) out.push_back(kv.second);
    g_collections = std::move(cols);
    return out;
}

std::unique_ptr<HidIo> openDevice(const HidDeviceInfo &info, std::string *error) {
    ensureInit();
    auto it = g_collections.find(info.key);
    if (it == g_collections.end()) {
        if (error) *error = "device not enumerated";
        return nullptr;
    }
    auto io = std::make_unique<HidapiIo>();
    for (const Collection &c : it->second)
        if (!io->add(c.path, c.reportId, error)) return nullptr;
    if (io->empty()) return nullptr;
    return io;
}

const char *discoveryBackend() { return "hidapi"; }

} // namespace hid
