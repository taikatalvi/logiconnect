#pragma once
// Button actions the Linux backend can assign. An action is either a native remap
// (0x1B04 remap to another control ID, works without the daemon running) or a diverted
// button whose presses the daemon turns into key/button events through uinput.
#include <cstdint>
#include <string>
#include <vector>

namespace hid {

// Linux input event codes (linux/input-event-codes.h)
namespace key {
enum : int {
    Esc = 1, Tab = 15, Y = 21, Z = 44, X = 45, C = 46, V = 47, D = 32, A = 30,
    LeftCtrl = 29, LeftShift = 42, LeftAlt = 56, LeftMeta = 125,
    Print = 99, PageUp = 104, Left = 105, Right = 106, PageDown = 109,
    Mute = 113, VolumeDown = 114, VolumeUp = 115,
    NextSong = 163, PlayPause = 164, PreviousSong = 165,
    BrightnessDown = 224, BrightnessUp = 225,
    BtnLeft = 0x110, BtnRight = 0x111, BtnMiddle = 0x112, BtnSide = 0x113, BtnExtra = 0x114,
};
}

struct ActionDef {
    const char *name;
    uint16_t nativeCid;        // control ID for a native remap, 0 when the action is emulated
    std::vector<int> keys;     // codes pressed together (modifiers first)
};

const std::vector<ActionDef> &actionTable();
const ActionDef *findAction(const std::string &name);

constexpr const char *kActionDefault = "Default";
constexpr const char *kActionDisabled = "Disabled";
constexpr const char *kActionSmartShift = "SmartShift Toggle";

// All key codes any action can emit (to register them with uinput).
std::vector<int> allActionKeys();

// Sink for emulated input. VirtualInput::create returns the uinput implementation on
// Linux and nullptr elsewhere.
class InputSink {
public:
    virtual ~InputSink() = default;
    virtual void send(const std::vector<int> &keys, bool down) = 0;
};

class VirtualInput : public InputSink {
public:
    static VirtualInput *create(std::string *error);
    ~VirtualInput() override;
    void send(const std::vector<int> &keys, bool down) override;

private:
    explicit VirtualInput(int fd) : m_fd(fd) {}
    void emitEvent(int type, int code, int value);
    int m_fd = -1;
};

} // namespace hid
