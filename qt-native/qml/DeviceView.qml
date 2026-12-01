import QtQuick
import QtQuick.Controls.Basic
import LogiNative

Item {
    id: root
    signal back()

    property var dev: agent.currentDevice
    property int tab: autoTab
    readonly property bool isMouse: dev.type === "mouse"

    property var assigning: null   // button currently being reassigned
    Component.onCompleted: if (autoDialog && dev.buttons && dev.buttons.length > 0) { tab = 1; assigning = dev.buttons[0]; }
    readonly property var actions: [
        "Left Click", "Right Click", "Middle Click", "Back", "Forward", "Gestures",
        "Mission Control", "Launchpad", "Copy", "Paste", "Play / Pause",
        "Volume Up", "Volume Down", "Keystroke", "Launch Application"
    ]

    // ---------- header ----------
    Item {
        id: header
        anchors { top: parent.top; left: parent.left; right: parent.right }
        height: 80

        Row {
            anchors { left: parent.left; leftMargin: 28; verticalCenter: parent.verticalCenter }
            spacing: 14
            Text {
                text: Theme.ic.back; font.family: iconFont; font.pixelSize: 26; color: Theme.text
                anchors.verticalCenter: parent.verticalCenter
                TapHandler { onTapped: root.back() }
                HoverHandler { id: bh }
                opacity: bh.hovered ? 1 : 0.8
            }
            Text { text: Theme.devGlyph(root.dev.type); font.family: iconFont; font.pixelSize: 30; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
            Text { text: root.dev.name || ""; font.family: uiFont; font.pixelSize: 22; font.weight: Font.Bold; color: Theme.text; anchors.verticalCenter: parent.verticalCenter }
        }

        Row {   // battery
            anchors { right: parent.right; rightMargin: 36; verticalCenter: parent.verticalCenter }
            spacing: 8
            Text {
                text: Theme.ic.theme; font.family: iconFont; font.pixelSize: 18; color: Theme.muted
                anchors.verticalCenter: parent.verticalCenter
                HoverHandler { cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: Theme.toggle() }
            }
            Rectangle { width: 1; height: 20; color: Theme.line; anchors.verticalCenter: parent.verticalCenter }
            Text { text: (root.dev.battery ? root.dev.battery.percentage : 0) + "%"
                   font.family: uiFont; font.pixelSize: 14; font.weight: Font.Bold; color: Theme.battGreen; anchors.verticalCenter: parent.verticalCenter }
            Text { text: Theme.batGlyph(root.dev.battery ? root.dev.battery.percentage : 0)
                   font.family: iconFont; font.pixelSize: 17; color: Theme.battGreen; anchors.verticalCenter: parent.verticalCenter }
            Text { text: Theme.connGlyph(root.dev); font.family: iconFont; font.pixelSize: 15; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
            Text { text: Theme.connLabel(root.dev); visible: text !== ""
                   font.family: uiFont; font.pixelSize: 13; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
    }

    // ---------- tabs ----------
    Row {
        id: tabs
        anchors { top: header.bottom; left: parent.left; leftMargin: 28; topMargin: 8 }
        spacing: 28
        Repeater {
            model: [ (root.isMouse ? "Point & Scroll" : "Lighting"), "Buttons" ]
            delegate: Item {
                required property int index
                required property string modelData
                width: lbl.width; height: 40
                Text { id: lbl; anchors.centerIn: parent; text: modelData; font.family: uiFont; font.pixelSize: 14
                       color: root.tab === index ? Theme.text : Theme.muted
                       font.weight: root.tab === index ? Font.DemiBold : Font.Normal }
                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 2; radius: 1
                            color: Theme.accent; visible: root.tab === index }
                TapHandler { onTapped: root.tab = index }
            }
        }
    }
    Rectangle {
        anchors { top: tabs.bottom; left: parent.left; right: parent.right }
        height: 1; color: Theme.line
    }

    // ---------- slider helper ----------
    component Setting : Column {
        id: cfg
        property string label
        property real from: 0
        property real to: 100
        property real value: 0
        property string suffix: ""
        signal committed(real v)
        width: 380; spacing: 8
        Row {
            width: cfg.width
            Text { text: cfg.label; font.family: uiFont; font.pixelSize: 14; color: Theme.text; width: cfg.width - valLbl.width }
            Text { id: valLbl; text: Math.round(sl.value) + cfg.suffix; font.family: uiFont; font.pixelSize: 14; font.weight: Font.DemiBold; color: Theme.accent }
        }
        Slider {
            id: sl; width: cfg.width; from: cfg.from; to: cfg.to; value: cfg.value
            onPressedChanged: if (!pressed) cfg.committed(sl.value)
            background: Rectangle {
                x: sl.leftPadding; y: sl.topPadding + sl.availableHeight/2 - 2
                width: sl.availableWidth; height: 4; radius: 2; color: Theme.line
                Rectangle { width: sl.visualPosition * parent.width; height: parent.height; radius: 2; color: Theme.accent }
            }
            handle: Rectangle {
                x: sl.leftPadding + sl.visualPosition * (sl.availableWidth - width)
                y: sl.topPadding + sl.availableHeight/2 - height/2
                width: 18; height: 18; radius: 9; color: Theme.accent; border.color: Theme.accentInk; border.width: 1
            }
        }
    }

    // ---------- content ----------
    Item {
        anchors { top: tabs.bottom; left: parent.left; right: parent.right; bottom: parent.bottom; topMargin: 10 }

        // Point & Scroll / Lighting
        Column {
            visible: root.tab === 0
            anchors { left: parent.left; leftMargin: 40; top: parent.top; topMargin: 30 }
            spacing: 34

            // mouse: DPI + pointer + scroll
            Setting {
                visible: root.isMouse
                label: "Pointer sensitivity (DPI)"; suffix: " DPI"
                from: root.dev.dpi ? root.dev.dpi.min : 200
                to:   root.dev.dpi ? root.dev.dpi.max : 8000
                value: root.dev.dpi ? root.dev.dpi.current : 1000
                onCommitted: function(v){ agent.updateCurrent({ "dpi": { "current": Math.round(v) } }); }
            }
            Setting {
                visible: root.isMouse
                label: "Pointer speed"
                from: 0; to: 10; value: root.dev.pointerSpeed || 0
                onCommitted: function(v){ agent.updateCurrent({ "pointerSpeed": Math.round(v) }); }
            }
            Setting {
                visible: root.isMouse
                label: "Scroll speed"
                from: 0; to: 10; value: root.dev.scrollSpeed || 0
                onCommitted: function(v){ agent.updateCurrent({ "scrollSpeed": Math.round(v) }); }
            }
            // keyboard: backlight
            Setting {
                visible: !root.isMouse
                label: "Backlight brightness"; suffix: " %"
                from: 0; to: (root.dev.backlight ? root.dev.backlight.max : 100)
                value: root.dev.backlight ? root.dev.backlight.level : 0
                onCommitted: function(v){ agent.updateCurrent({ "backlight": { "level": Math.round(v) } }); }
            }
        }

        // Buttons
        Column {
            visible: root.tab === 1
            anchors { left: parent.left; right: parent.right; top: parent.top; topMargin: 20; leftMargin: 40; rightMargin: 40 }
            Repeater {
                model: root.dev.buttons || []
                delegate: Rectangle {
                    required property var modelData
                    width: parent.width; height: 56
                    color: brow.hovered ? Theme.surface : "transparent"
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
                    Text { anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
                           text: modelData.label; font.family: uiFont; font.pixelSize: 15; color: Theme.text }
                    Row {
                        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
                        spacing: 10
                        Text { text: modelData.action; font.family: uiFont; font.pixelSize: 14; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: Theme.ic.back; font.family: iconFont; font.pixelSize: 16; color: Theme.muted; rotation: 180; anchors.verticalCenter: parent.verticalCenter }
                    }
                    HoverHandler { id: brow; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: root.assigning = modelData }
                }
            }
        }
    }

    // ---------- action-assignment modal ----------
    Rectangle {
        anchors.fill: parent
        visible: root.assigning !== null
        color: "#000000"
        opacity: root.assigning !== null ? 0.55 : 0
        Behavior on opacity { NumberAnimation { duration: 120 } }
        MouseArea { anchors.fill: parent; onClicked: root.assigning = null }
    }
    Rectangle {
        id: dialog
        visible: root.assigning !== null
        anchors.centerIn: parent
        width: 380
        height: Math.min(560, 112 + root.actions.length * 44)
        radius: 14; color: Theme.surface; border.color: Theme.line; border.width: 1
        MouseArea { anchors.fill: parent }   // swallow outside-close clicks

        Column {
            anchors.fill: parent
            Item {
                width: parent.width; height: 56
                Text {
                    anchors { left: parent.left; leftMargin: 20; verticalCenter: parent.verticalCenter }
                    text: "Assign: " + (root.assigning ? root.assigning.label : "")
                    font.family: uiFont; font.pixelSize: 16; font.weight: Font.DemiBold; color: Theme.text
                }
                Text {
                    anchors { right: parent.right; rightMargin: 18; verticalCenter: parent.verticalCenter }
                    text: Theme.ic.close; font.family: iconFont; font.pixelSize: 16; color: Theme.muted
                    TapHandler { onTapped: root.assigning = null }
                }
            }
            Rectangle { width: parent.width; height: 1; color: Theme.line }
            ListView {
                width: parent.width; height: parent.height - 57; clip: true
                model: root.actions
                delegate: Rectangle {
                    required property string modelData
                    property bool current: root.assigning && root.assigning.action === modelData
                    width: ListView.view.width; height: 44
                    color: ahover.hovered ? Theme.surface2 : "transparent"
                    Text {
                        anchors { left: parent.left; leftMargin: 20; verticalCenter: parent.verticalCenter }
                        text: modelData; font.family: uiFont; font.pixelSize: 14
                        color: parent.current ? Theme.accent : Theme.text
                        font.weight: parent.current ? Font.DemiBold : Font.Normal
                    }
                    Rectangle {
                        visible: parent.current
                        anchors { right: parent.right; rightMargin: 20; verticalCenter: parent.verticalCenter }
                        width: 8; height: 8; radius: 4; color: Theme.accent
                    }
                    HoverHandler { id: ahover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: { agent.setButtonAction(root.assigning.id, modelData); root.assigning = null; } }
                }
            }
        }
    }
}
