// Windows: key combinations, media keys and mouse buttons through SendInput.
#include "Actions.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <map>

namespace hid {

namespace {

struct Vk {
    WORD vk;
    bool extended;
};

const std::map<int, Vk> &keyMap() {
    static const std::map<int, Vk> m = {
        {key::A, {'A', false}}, {key::S, {'S', false}}, {key::D, {'D', false}},
        {key::Z, {'Z', false}}, {key::X, {'X', false}}, {key::C, {'C', false}},
        {key::V, {'V', false}}, {key::Y, {'Y', false}}, {key::Three, {'3', false}},
        {key::Four, {'4', false}}, {key::Tab, {VK_TAB, false}}, {key::Esc, {VK_ESCAPE, false}},
        {key::LeftCtrl, {VK_LCONTROL, false}}, {key::LeftShift, {VK_LSHIFT, false}},
        {key::LeftAlt, {VK_LMENU, false}}, {key::LeftMeta, {VK_LWIN, true}},
        {key::F11, {VK_F11, false}}, {key::Print, {VK_SNAPSHOT, true}},
        {key::PageUp, {VK_PRIOR, true}}, {key::PageDown, {VK_NEXT, true}},
        {key::Left, {VK_LEFT, true}}, {key::Right, {VK_RIGHT, true}},
        {key::Up, {VK_UP, true}}, {key::Down, {VK_DOWN, true}},
        {key::Mute, {VK_VOLUME_MUTE, true}}, {key::VolumeDown, {VK_VOLUME_DOWN, true}},
        {key::VolumeUp, {VK_VOLUME_UP, true}}, {key::NextSong, {VK_MEDIA_NEXT_TRACK, true}},
        {key::PlayPause, {VK_MEDIA_PLAY_PAUSE, true}}, {key::PreviousSong, {VK_MEDIA_PREV_TRACK, true}},
    };
    return m;
}

class WinSink : public InputSink {
public:
    void send(const std::vector<int> &keys, bool down) override {
        std::vector<INPUT> in;
        auto add = [&](int code) {
            INPUT i;
            ZeroMemory(&i, sizeof(i));
            if (code >= key::BtnLeft && code <= key::BtnExtra) {
                i.type = INPUT_MOUSE;
                switch (code) {
                case key::BtnLeft: i.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP; break;
                case key::BtnRight: i.mi.dwFlags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP; break;
                case key::BtnMiddle: i.mi.dwFlags = down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP; break;
                default:
                    i.mi.dwFlags = down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP;
                    i.mi.mouseData = code == key::BtnSide ? XBUTTON1 : XBUTTON2;
                }
                in.push_back(i);
                return;
            }
            auto it = keyMap().find(code);
            if (it == keyMap().end()) return;   // e.g. brightness: no virtual key
            i.type = INPUT_KEYBOARD;
            i.ki.wVk = it->second.vk;
            // some apps (games, remote desktop) read scan codes, not virtual keys
            i.ki.wScan = WORD(MapVirtualKeyW(it->second.vk, MAPVK_VK_TO_VSC));
            i.ki.dwFlags = (down ? 0 : KEYEVENTF_KEYUP) | (it->second.extended ? KEYEVENTF_EXTENDEDKEY : 0);
            in.push_back(i);
        };
        if (down) {
            for (int k : keys) add(k);
        } else {
            for (auto it = keys.rbegin(); it != keys.rend(); ++it) add(*it);
        }
        // fewer events than sent: input to an elevated window is blocked (UIPI)
        if (!in.empty()) SendInput(UINT(in.size()), in.data(), sizeof(INPUT));
    }
};

} // namespace

InputSink *createInputSink(std::string *) { return new WinSink(); }

} // namespace hid
