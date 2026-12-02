#include "Actions.h"
#include <algorithm>
#include <cerrno>
#include <cstring>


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
        {kActionGestures, 0, {}},
        {"Copy", 0, {LeftCtrl, C}, {LeftMeta, C}, {}},
        {"Paste", 0, {LeftCtrl, V}, {LeftMeta, V}, {}},
        {"Cut", 0, {LeftCtrl, X}, {LeftMeta, X}, {}},
        {"Undo", 0, {LeftCtrl, Z}, {LeftMeta, Z}, {}},
        {"Redo", 0, {LeftCtrl, LeftShift, Z}, {LeftMeta, LeftShift, Z}, {LeftCtrl, Y}},
        {"Select All", 0, {LeftCtrl, A}, {LeftMeta, A}, {}},
        {"Play / Pause", 0, {PlayPause}},
        {"Next Track", 0, {NextSong}},
        {"Previous Track", 0, {PreviousSong}},
        {"Volume Up", 0, {VolumeUp}},
        {"Volume Down", 0, {VolumeDown}},
        {"Mute", 0, {Mute}},
        {"Activities Overview", 0, {LeftMeta}, {LeftCtrl, Up}, {LeftMeta, Tab}},
        {"Show Desktop", 0, {LeftMeta, D}, {F11}, {}},
        {"Previous Workspace", 0, {LeftMeta, PageUp}, {LeftCtrl, Left}, {LeftCtrl, LeftMeta, Left}},
        {"Next Workspace", 0, {LeftMeta, PageDown}, {LeftCtrl, Right}, {LeftCtrl, LeftMeta, Right}},
        {"Switch Application", 0, {LeftAlt, Tab}, {LeftMeta, Tab}, {}},
        {"Screenshot", 0, {Print}, {LeftMeta, LeftShift, Four}, {LeftMeta, LeftShift, S}},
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

const char *gestureDirectionName(GestureDirection d) {
    switch (d) {
    case GestureDirection::Click: return "click";
    case GestureDirection::Up: return "up";
    case GestureDirection::Down: return "down";
    case GestureDirection::Left: return "left";
    case GestureDirection::Right: return "right";
    }
    return "click";
}

GestureDirection classifyGesture(int dx, int dy, int threshold) {
    const int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (ax < threshold && ay < threshold) return GestureDirection::Click;
    if (ax > ay) return dx > 0 ? GestureDirection::Right : GestureDirection::Left;
    return dy > 0 ? GestureDirection::Down : GestureDirection::Up;
}

const char *defaultGestureAction(GestureDirection d) {
    switch (d) {
    case GestureDirection::Click: return "Activities Overview";
    case GestureDirection::Up: return "Activities Overview";
    case GestureDirection::Down: return "Show Desktop";
    case GestureDirection::Left: return "Previous Workspace";
    case GestureDirection::Right: return "Next Workspace";
    }
    return kActionDisabled;
}

const std::vector<int> &platformKeys(const ActionDef &a) {
#if defined(__APPLE__)
    return a.macKeys.empty() ? a.keys : a.macKeys;
#elif defined(_WIN32)
    return a.winKeys.empty() ? a.keys : a.winKeys;
#else
    return a.keys;
#endif
}

std::vector<int> allActionKeys() {
    std::vector<int> out;
    for (const ActionDef &a : actionTable())
        for (int k : platformKeys(a))
            if (std::find(out.begin(), out.end(), k) == out.end()) out.push_back(k);
    return out;
}

} // namespace hid
