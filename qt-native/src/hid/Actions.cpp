#include "Actions.h"
#include <algorithm>
#include <cerrno>
#include <cstring>

#ifdef __linux__
#include <fcntl.h>
#include <linux/uinput.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace hid {

const std::vector<ActionDef> &actionTable() {
    using namespace key;
    static const std::vector<ActionDef> t = {
        {kActionDefault, 0, {}},
        {"Left Click", 0x0050, {BtnLeft}},
        {"Right Click", 0x0051, {BtnRight}},
        {"Middle Click", 0x0052, {BtnMiddle}},
        {"Back", 0x0053, {BtnSide}},
        {"Forward", 0x0056, {BtnExtra}},
        {kActionSmartShift, 0x00C4, {}},
        {"Copy", 0, {LeftCtrl, C}},
        {"Paste", 0, {LeftCtrl, V}},
        {"Cut", 0, {LeftCtrl, X}},
        {"Undo", 0, {LeftCtrl, Z}},
        {"Redo", 0, {LeftCtrl, LeftShift, Z}},
        {"Select All", 0, {LeftCtrl, A}},
        {"Play / Pause", 0, {PlayPause}},
        {"Next Track", 0, {NextSong}},
        {"Previous Track", 0, {PreviousSong}},
        {"Volume Up", 0, {VolumeUp}},
        {"Volume Down", 0, {VolumeDown}},
        {"Mute", 0, {Mute}},
        {"Activities Overview", 0, {LeftMeta}},
        {"Show Desktop", 0, {LeftMeta, D}},
        {"Previous Workspace", 0, {LeftMeta, PageUp}},
        {"Next Workspace", 0, {LeftMeta, PageDown}},
        {"Switch Application", 0, {LeftAlt, Tab}},
        {"Screenshot", 0, {Print}},
        {"Brightness Up", 0, {BrightnessUp}},
        {"Brightness Down", 0, {BrightnessDown}},
        {kActionDisabled, 0, {}},
    };
    return t;
}

const ActionDef *findAction(const std::string &name) {
    for (const ActionDef &a : actionTable())
        if (name == a.name) return &a;
    return nullptr;
}

std::vector<int> allActionKeys() {
    std::vector<int> out;
    for (const ActionDef &a : actionTable())
        for (int k : a.keys)
            if (std::find(out.begin(), out.end(), k) == out.end()) out.push_back(k);
    return out;
}

#ifdef __linux__

VirtualInput *VirtualInput::create(std::string *error) {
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
    setup.id.product = 0x0000;
    std::strncpy(setup.name, "logiconnect virtual input", UINPUT_MAX_NAME_SIZE - 1);
    if (::ioctl(fd, UI_DEV_SETUP, &setup) < 0 || ::ioctl(fd, UI_DEV_CREATE) < 0) {
        if (error) *error = std::string("uinput setup: ") + std::strerror(errno);
        ::close(fd);
        return nullptr;
    }
    return new VirtualInput(fd);
}

VirtualInput::~VirtualInput() {
    if (m_fd >= 0) {
        ::ioctl(m_fd, UI_DEV_DESTROY);
        ::close(m_fd);
    }
}

void VirtualInput::emitEvent(int type, int code, int value) {
    input_event ev;
    std::memset(&ev, 0, sizeof(ev));
    ev.type = uint16_t(type);
    ev.code = uint16_t(code);
    ev.value = value;
    if (::write(m_fd, &ev, sizeof(ev)) < 0) { /* dropped event */ }
}

void VirtualInput::send(const std::vector<int> &keys, bool down) {
    if (down) {
        for (int k : keys) emitEvent(EV_KEY, k, 1);
    } else {
        for (auto it = keys.rbegin(); it != keys.rend(); ++it) emitEvent(EV_KEY, *it, 0);
    }
    emitEvent(EV_SYN, SYN_REPORT, 0);
}

#else

VirtualInput *VirtualInput::create(std::string *error) {
    if (error) *error = "uinput is only available on Linux";
    return nullptr;
}
VirtualInput::~VirtualInput() { (void)m_fd; }
void VirtualInput::emitEvent(int, int, int) {}
void VirtualInput::send(const std::vector<int> &, bool) {}

#endif

} // namespace hid
