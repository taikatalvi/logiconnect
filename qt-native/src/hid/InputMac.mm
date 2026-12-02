// macOS: key combinations and mouse buttons through CGEvent, media and brightness keys
// as NSEvent "system defined" events. Needs the Accessibility permission.
#include "Actions.h"
#import <AppKit/AppKit.h>
#include <ApplicationServices/ApplicationServices.h>
#include <map>

namespace hid {

namespace {

const std::map<int, CGKeyCode> &keyMap() {
    static const std::map<int, CGKeyCode> m = {
        {key::A, 0x00}, {key::S, 0x01}, {key::D, 0x02}, {key::Z, 0x06}, {key::X, 0x07},
        {key::C, 0x08}, {key::V, 0x09}, {key::Y, 0x10}, {key::Three, 0x14}, {key::Four, 0x15},
        {key::Tab, 0x30}, {key::Esc, 0x35}, {key::LeftMeta, 0x37}, {key::LeftShift, 0x38},
        {key::LeftAlt, 0x3A}, {key::LeftCtrl, 0x3B}, {key::F11, 0x67}, {key::Print, 0x69},
        {key::PageUp, 0x74}, {key::PageDown, 0x79}, {key::Left, 0x7B}, {key::Right, 0x7C},
        {key::Down, 0x7D}, {key::Up, 0x7E},
    };
    return m;
}

// NX_KEYTYPE_* values (IOKit/hidsystem/ev_keymap.h)
int mediaKey(int code) {
    switch (code) {
    case key::VolumeUp: return 0;
    case key::VolumeDown: return 1;
    case key::BrightnessUp: return 2;
    case key::BrightnessDown: return 3;
    case key::Mute: return 7;
    case key::PlayPause: return 16;
    case key::NextSong: return 17;
    case key::PreviousSong: return 18;
    default: return -1;
    }
}

CGEventFlags modifierFlag(int code) {
    switch (code) {
    case key::LeftMeta: return kCGEventFlagMaskCommand;
    case key::LeftShift: return kCGEventFlagMaskShift;
    case key::LeftAlt: return kCGEventFlagMaskAlternate;
    case key::LeftCtrl: return kCGEventFlagMaskControl;
    default: return 0;
    }
}

class MacSink : public InputSink {
public:
    // Modifier state is tracked as keys go down and up, so every event carries the
    // flags that are actually held at that moment (Cmd-down already has Cmd set,
    // Cmd-up has it cleared).
    void send(const std::vector<int> &keys, bool down) override {
        if (down) {
            for (int k : keys) {
                m_flags |= modifierFlag(k);
                one(k, true);
            }
        } else {
            for (auto it = keys.rbegin(); it != keys.rend(); ++it) {
                m_flags &= ~modifierFlag(*it);
                one(*it, false);
            }
        }
    }

private:
    void one(int code, bool down) {
        if (code >= key::BtnLeft && code <= key::BtnExtra) return mouse(code, down);
        const int media = mediaKey(code);
        if (media >= 0) return system(media, down);
        auto it = keyMap().find(code);
        if (it == keyMap().end()) return;
        CGEventRef e = CGEventCreateKeyboardEvent(nullptr, it->second, down);
        CGEventSetFlags(e, m_flags);
        CGEventPost(kCGHIDEventTap, e);
        CFRelease(e);
    }

    void mouse(int code, bool down) {
        CGEventRef where = CGEventCreate(nullptr);
        const CGPoint pos = CGEventGetLocation(where);
        CFRelease(where);
        CGEventType type;
        CGMouseButton button;
        if (code == key::BtnLeft) {
            type = down ? kCGEventLeftMouseDown : kCGEventLeftMouseUp;
            button = kCGMouseButtonLeft;
        } else if (code == key::BtnRight) {
            type = down ? kCGEventRightMouseDown : kCGEventRightMouseUp;
            button = kCGMouseButtonRight;
        } else {
            type = down ? kCGEventOtherMouseDown : kCGEventOtherMouseUp;
            button = CGMouseButton(code == key::BtnMiddle ? 2 : code == key::BtnSide ? 3 : 4);
        }
        CGEventRef e = CGEventCreateMouseEvent(nullptr, type, pos, button);
        CGEventSetIntegerValueField(e, kCGMouseEventButtonNumber, int64_t(button));
        CGEventPost(kCGHIDEventTap, e);
        CFRelease(e);
    }

    void system(int nxKey, bool down) {
        @autoreleasepool {
            const NSInteger data1 = (nxKey << 16) | ((down ? 0xA : 0xB) << 8);
            NSEvent *ev = [NSEvent otherEventWithType:NSEventTypeSystemDefined
                                             location:NSZeroPoint
                                        modifierFlags:(down ? 0xA00 : 0xB00)
                                            timestamp:0
                                         windowNumber:0
                                              context:nil
                                              subtype:8
                                                data1:data1
                                                data2:-1];
            CGEventPost(kCGHIDEventTap, [ev CGEvent]);
        }
    }

    CGEventFlags m_flags = 0;
};

} // namespace

InputSink *createInputSink(std::string *error) {
    if (!AXIsProcessTrusted() && error)
        *error = "grant Accessibility to this program (System Settings > Privacy & Security), "
                 "otherwise macOS drops the emulated events";
    return new MacSink();
}

} // namespace hid
