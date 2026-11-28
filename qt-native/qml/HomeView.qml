import QtQuick
import LogiNative

Item {
    id: root
    signal openDevice(string id)

    // ---------- top bar ----------
    Item {
        id: topbar
        anchors { top: parent.top; left: parent.left; right: parent.right }
        height: 80

        Text {
            anchors { left: parent.left; leftMargin: 40; verticalCenter: parent.verticalCenter }
            text: agent.greeting
            color: Theme.text
            font.family: uiFont; font.pixelSize: 30; font.weight: Font.Bold
        }
        Row {
            anchors { right: parent.right; rightMargin: 36; verticalCenter: parent.verticalCenter }
            spacing: 20
            Row {
                spacing: 9; anchors.verticalCenter: parent.verticalCenter
                Text { text: Theme.ic.add; font.family: iconFont; font.pixelSize: 17; color: Theme.text; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "ADD DEVICE"; font.family: uiFont; font.pixelSize: 13; font.letterSpacing: 1.3; color: Theme.text; anchors.verticalCenter: parent.verticalCenter }
            }
            Rectangle { width: 1; height: 24; color: Theme.line; anchors.verticalCenter: parent.verticalCenter }
            Text {
                text: Theme.ic.theme; font.family: iconFont; font.pixelSize: 20; color: Theme.text
                anchors.verticalCenter: parent.verticalCenter
                HoverHandler { cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: Theme.toggle() }
            }
            Text { text: Theme.ic.account;  font.family: iconFont; font.pixelSize: 20; color: Theme.text; anchors.verticalCenter: parent.verticalCenter }
            Text { text: Theme.ic.settings; font.family: iconFont; font.pixelSize: 20; color: Theme.text; anchors.verticalCenter: parent.verticalCenter }
        }
    }

    // ---------- device cards ----------
    Row {
        anchors.centerIn: parent
        spacing: 28
        visible: agent.devices.length > 0

        Repeater {
            model: agent.devices
            delegate: Rectangle {
                id: card
                required property var modelData
                width: 230; height: 270; radius: 16
                color: hover.hovered ? Theme.surface2 : Theme.surface
                border.color: hover.hovered ? Theme.accentDim : "transparent"
                border.width: 1
                Behavior on color { ColorAnimation { duration: 120 } }

                Column {
                    anchors.centerIn: parent
                    spacing: 16
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: Theme.devGlyph(card.modelData.type)
                        font.family: iconFont; font.pixelSize: 96; color: Theme.deviceGlyph
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: card.modelData.name
                        font.family: uiFont; font.pixelSize: 16; font.weight: Font.DemiBold; color: Theme.text
                    }
                    Row {
                        anchors.horizontalCenter: parent.horizontalCenter
                        spacing: 7
                        Text { text: (card.modelData.battery ? card.modelData.battery.percentage : 0) + "%"
                               font.family: uiFont; font.pixelSize: 13; font.weight: Font.Bold; color: Theme.battGreen
                               anchors.verticalCenter: parent.verticalCenter }
                        Text { text: Theme.batGlyph(card.modelData.battery ? card.modelData.battery.percentage : 0)
                               font.family: iconFont; font.pixelSize: 16; color: Theme.battGreen
                               anchors.verticalCenter: parent.verticalCenter }
                        Text { text: Theme.ic.bluetooth; font.family: iconFont; font.pixelSize: 15; color: Theme.muted
                               anchors.verticalCenter: parent.verticalCenter }
                    }
                }
                HoverHandler { id: hover }
                TapHandler { onTapped: root.openDevice(card.modelData.id) }
            }
        }
    }

    // ---------- connecting state ----------
    Column {
        anchors.centerIn: parent
        spacing: 12
        visible: agent.devices.length === 0
        Text { anchors.horizontalCenter: parent.horizontalCenter
               text: agent.linkUp ? "Waiting for devices…" : "Connecting to agent…"
               color: Theme.muted; font.family: uiFont; font.pixelSize: 15 }
    }
}
