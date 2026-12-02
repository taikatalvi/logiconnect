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
    S = 31, Three = 4, Four = 5, F11 = 87, Up = 103, Down = 108,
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
    std::vector<int> keys;     // Linux: codes pressed together (modifiers first)
    std::vector<int> macKeys = {};  // macOS shortcut, in the same code space (empty = keys)
    std::vector<int> winKeys = {};  // Windows shortcut (empty = keys)
};

// The key combination for this platform, as Linux input codes.
const std::vector<int> &platformKeys(const ActionDef &a);

const std::vector<ActionDef> &actionTable();
const ActionDef *findAction(const std::string &name);

constexpr const char *kActionDefault = "Default";
constexpr const char *kActionDisabled = "Disabled";
constexpr const char *kActionSmartShift = "SmartShift Toggle";
// Hold the control and move the mouse: one action per direction (see GestureDirection).
constexpr const char *kActionGestures = "Gestures";

enum class GestureDirection { Click, Up, Down, Left, Right };
const char *gestureDirectionName(GestureDirection d);   // "click", "up", ...
// Movement (sum of raw XY while held) below this, in sensor counts, counts as a click.
constexpr int kGestureThreshold = 50;
// Direction of a finished gesture: the dominant axis wins, screen coordinates (dy < 0 = up).
GestureDirection classifyGesture(int dx, int dy, int threshold = kGestureThreshold);
// Default action for each direction of a newly assigned gesture button.
const char *defaultGestureAction(GestureDirection d);

// All key codes any action can emit (to register them with uinput).
std::vector<int> allActionKeys();

// Sink for emulated input: uinput on Linux, CGEvent on macOS, SendInput on Windows.
class InputSink {
public:
    virtual ~InputSink() = default;
    // keys are Linux input codes; each sink translates them for its platform
    virtual void send(const std::vector<int> &keys, bool down) = 0;
};

// Returns nullptr (and sets error) when input emulation is unavailable.
InputSink *createInputSink(std::string *error);

} // namespace hid
