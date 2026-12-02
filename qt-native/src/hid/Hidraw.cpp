#include "Hidraw.h"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <fstream>
#include <poll.h>
#include <sstream>
#include <unistd.h>

namespace hid {

static std::string readText(const std::string &path) {
    std::ifstream f(path);
    if (!f) return {};
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

static Bytes readBinary(const std::string &path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    return Bytes(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static std::string linkBase(const std::string &path) {
    char buf[512];
    const ssize_t n = ::readlink(path.c_str(), buf, sizeof(buf) - 1);
    if (n <= 0) return {};
    buf[n] = 0;
    const char *slash = std::strrchr(buf, '/');
    return slash ? std::string(slash + 1) : std::string(buf);
}

void parseHidUevent(const std::string &text, HidrawNode &n) {
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq), val = line.substr(eq + 1);
        if (key == "HID_ID") {              // BBBB:VVVVVVVV:PPPPPPPP
            unsigned bus = 0, vid = 0, pid = 0;
            if (std::sscanf(val.c_str(), "%x:%x:%x", &bus, &vid, &pid) == 3) {
                n.bus = int(bus);
                n.vendor = uint16_t(vid);
                n.product = uint16_t(pid);
            }
        } else if (key == "HID_NAME") {
            n.name = val;
        } else if (key == "HID_PHYS") {
            n.phys = val;
        } else if (key == "HID_UNIQ") {
            n.uniq = val;
        } else if (key == "DRIVER") {
            n.driver = val;
        }
    }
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

bool isDjChildNode(const HidrawNode &n) {
    return n.driver == "logitech-djdevice";
}

std::vector<HidrawNode> enumerateHidpp(const std::string &sysRoot) {
    std::vector<HidrawNode> out;
    DIR *dir = ::opendir(sysRoot.c_str());
    if (!dir) return out;
    while (dirent *e = ::readdir(dir)) {
        if (std::strncmp(e->d_name, "hidraw", 6) != 0) continue;
        HidrawNode n;
        n.sysName = e->d_name;
        n.devPath = "/dev/" + n.sysName;
        const std::string dev = sysRoot + "/" + n.sysName + "/device";
        parseHidUevent(readText(dev + "/uevent"), n);
        if (n.driver.empty()) n.driver = linkBase(dev + "/driver");
        if (n.vendor != kLogitechVendor) continue;
        n.reports = scanHidppReports(readBinary(dev + "/report_descriptor"));
        if (!n.reports.any()) continue;
        out.push_back(std::move(n));
    }
    ::closedir(dir);
    std::sort(out.begin(), out.end(),
              [](const HidrawNode &a, const HidrawNode &b) { return a.devPath < b.devPath; });
    return out;
}

std::unique_ptr<HidrawIo> HidrawIo::open(const std::string &devPath, std::string *error) {
    const int fd = ::open(devPath.c_str(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        if (error) *error = std::strerror(errno);
        return nullptr;
    }
    return std::unique_ptr<HidrawIo>(new HidrawIo(fd));
}

HidrawIo::~HidrawIo() {
    if (m_fd >= 0) ::close(m_fd);
}

bool HidrawIo::write(const Bytes &report) {
    for (;;) {
        const ssize_t n = ::write(m_fd, report.data(), report.size());
        if (n == ssize_t(report.size())) return true;
        if (n < 0 && errno == EINTR) continue;
        return false;
    }
}

int HidrawIo::read(Bytes &report, int timeoutMs) {
    pollfd p{m_fd, POLLIN, 0};
    const int r = ::poll(&p, 1, timeoutMs);
    if (r == 0) return 0;
    if (r < 0) return errno == EINTR ? 0 : -1;
    if (p.revents & (POLLERR | POLLHUP | POLLNVAL)) return -1;
    uint8_t buf[256];
    const ssize_t n = ::read(m_fd, buf, sizeof(buf));
    if (n < 0) return (errno == EAGAIN || errno == EINTR) ? 0 : -1;
    if (n == 0) return -1;
    report.assign(buf, buf + n);
    return 1;
}

} // namespace hid
