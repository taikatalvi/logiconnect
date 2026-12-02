import QtQuick
import LogiNative

// Light / dark switch: a round button with a hover highlight, so the target is bigger than the glyph.
Rectangle {
    id: btn
    property color iconColor: Theme.text
    width: 36; height: 36; radius: 18
    color: hover.hovered ? Theme.surface2 : "transparent"
    Behavior on color { ColorAnimation { duration: 100 } }
    Text {
        anchors.centerIn: parent
        text: Theme.ic.theme; font.family: iconFont; font.pixelSize: 22; color: btn.iconColor
    }
    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: Theme.toggle() }
    Accessible.role: Accessible.Button
    Accessible.name: Theme.dark ? "Switch to light theme" : "Switch to dark theme"
}
