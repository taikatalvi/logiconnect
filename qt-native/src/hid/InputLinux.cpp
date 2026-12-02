// Linux: a uinput virtual keyboard + mouse.
#include "Actions.h"
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <linux/uinput.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace hid {

namespace {

class UinputSink : public InputSink {
public:
    explicit UinputSink(int fd) : m_fd(fd) {}
    ~UinputSink() override {
        ::ioctl(m_fd, UI_DEV_DESTROY);
        ::close(m_fd);
    }
    void send(const std::vector<int> &keys, bool down) override {
        if (down) {
            for (int k : keys) event(EV_KEY, k, 1);
        } else {
            for (auto it = keys.rbegin(); it != keys.rend(); ++it) event(EV_KEY, *it, 0);
        }
        event(EV_SYN, SYN_REPORT, 0);
    }

private:
    void event(int type, int code, int value) {
        input_event ev;
        std::memset(&ev, 0, sizeof(ev));
        ev.type = uint16_t(type);
        ev.code = uint16_t(code);
        ev.value = value;
        if (::write(m_fd, &ev, sizeof(ev)) < 0) { /* dropped event */ }
    }
    int m_fd;
};

} // namespace

InputSink *createInputSink(std::string *error) {
    const int fd = ::open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        if (error) *error = std::string("/dev/uinput: ") + std::strerror(errno);
        return nullptr;
    }
    ::ioctl(fd, UI_SET_EVBIT, EV_KEY);
    ::ioctl(fd, UI_SET_EVBIT, EV_SYN);
    // relative axes make desktops treat the BTN_* codes as mouse buttons
    ::ioctl(fd, UI_SET_EVBIT, EV_REL);
    ::ioctl(fd, UI_SET_RELBIT, REL_X);
    ::ioctl(fd, UI_SET_RELBIT, REL_Y);
    for (int k : allActionKeys()) ::ioctl(fd, UI_SET_KEYBIT, k);

    uinput_setup setup;
    std::memset(&setup, 0, sizeof(setup));
    setup.id.bustype = BUS_VIRTUAL;
    setup.id.vendor = 0x046D;
    std::strncpy(setup.name, "logiconnect virtual input", UINPUT_MAX_NAME_SIZE - 1);
    if (::ioctl(fd, UI_DEV_SETUP, &setup) < 0 || ::ioctl(fd, UI_DEV_CREATE) < 0) {
        if (error) *error = std::string("uinput setup: ") + std::strerror(errno);
        ::close(fd);
        return nullptr;
    }
    return new UinputSink(fd);
}

} // namespace hid
