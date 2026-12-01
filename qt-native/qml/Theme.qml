pragma Singleton
import QtQuick

// Design tokens extracted from the real app, with live dark/light switching.
// Dark accent #00ead0 · Light accent #814efa (both from _design_tokens).
QtObject {
    property bool dark: true

    readonly property color bg:          dark ? "#111214" : "#ffffff"
    readonly property color surface:     dark ? "#1a1c1e" : "#f4f4f5"
    readonly property color surface2:    dark ? "#232629" : "#ececee"
    readonly property color accent:      dark ? "#00ead0" : "#814efa"
    readonly property color accentDim:   dark ? "#0b7d72" : "#c9b6fd"
    readonly property color accentInk:   dark ? "#0a3b36" : "#5a35b0"
    readonly property color text:        dark ? "#fbfbfb" : "#222425"
    readonly property color muted:       dark ? "#8a8d90" : "#8a8d90"
    readonly property color line:        dark ? "#2c2e31" : "#e5e5e7"
    readonly property color battGreen:   dark ? "#49e06a" : "#2bb34e"
    readonly property color deviceGlyph: dark ? "#6a6e72" : "#c2c4c8"
    readonly property color pillBg:      dark ? "#000000" : "#f0f0f2"

    // iconfont codepoints (from _design_icons.txt)
    readonly property var ic: ({
        account: "", add: "", settings: "", activity: "",
        devicesettings: "", bluetooth: "", mouse: "",
        keyboard: "", scroll: "", gesture: "",
        backlight: "", back: "", close: "", theme: "",
        batFull: "", batAlmostFull: "", batMid: "",
        batAlmostEmpty: "", batEmpty: "", batCharging: ""
    })

    function batGlyph(p) {
        if (p >= 90) return ic.batFull;
        if (p >= 65) return ic.batAlmostFull;
        if (p >= 35) return ic.batMid;
        if (p >= 12) return ic.batAlmostEmpty;
        return ic.batEmpty;
    }
    // connection glyph from the agent's BusType: Bluetooth/BLE/BLEpp, receiver, or cable
    function connGlyph(dev) {
        if (!dev || dev.busType === undefined) return ic.bluetooth;
        if (dev.bluetooth) return ic.bluetooth;
        return dev.busType === 0 ? "" : "";   // donglewired : dongle
    }
    function connLabel(dev) {
        if (!dev || !dev.busName) return "";
        return dev.linkName ? dev.busName + " · " + dev.linkName : dev.busName;
    }
    function devGlyph(type) { return type === "keyboard" ? ic.keyboard : ic.mouse; }
    function toggle() { dark = !dark; }
}
