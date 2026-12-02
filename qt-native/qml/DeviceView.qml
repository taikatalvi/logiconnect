import QtQuick
import QtQuick.Controls.Basic
import LogiNative

Item {
    id: root
    signal back()

    property var dev: agent.currentDevice
    property int tab: autoTab
    readonly property bool isMouse: dev.type === "mouse"

    // what the assignment dialog edits: a button ({id, label, action, ...}) or one gesture
    // direction ({gesture: true, id, direction, label, action})
    property var assigning: null
    readonly property bool assigningGesture: !!(assigning && assigning.gesture)
    readonly property var gestureDirs: [
        { key: "click", label: "Click" }, { key: "up", label: "Swipe up" },
        { key: "down", label: "Swipe down" }, { key: "left", label: "Swipe left" },
        { key: "right", label: "Swipe right" }
    ]
    // dialog choices: gestures cannot nest; "Gestures" only on controls that report movement
    readonly property var dialogActions: {
        if (assigningGesture)
            return dev.gestureActions || actions.filter(a => a !== "Default" && a !== "Gestures");
        if (dev.gestureActions && assigning && !assigning.gestureCapable)
            return actions.filter(a => a !== "Gestures");
        return actions;
    }
    Component.onCompleted: if (autoDialog && dev.buttons && dev.buttons.length > 0) { tab = 1; assigning = dev.buttons[0]; }
    // the device's own action list (hidagent) or the mock agent's defaults
    readonly property var actions: dev.actions || defaultActions
    readonly property var defaultActions: [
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
            Text { visible: root.dev.online === false; text: "OFFLINE"; font.family: uiFont; font.pixelSize: 12
                   font.letterSpacing: 1.2; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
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
        property real step: 1
        signal committed(real v)
        width: 380; spacing: 8
        Row {
            width: cfg.width
            Text { text: cfg.label; font.family: uiFont; font.pixelSize: 14; color: Theme.text; width: cfg.width - valLbl.width }
            Text { id: valLbl; text: Math.round(sl.value) + cfg.suffix; font.family: uiFont; font.pixelSize: 14; font.weight: Font.DemiBold; color: Theme.accent }
        }
        Slider {
            id: sl; width: cfg.width; from: cfg.from; to: cfg.to; value: cfg.value
            stepSize: cfg.step; snapMode: Slider.SnapOnRelease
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

    // ---------- on/off row ----------
    component Toggle : Item {
        id: tg
        property string label
        property bool checked: false
        signal toggled(bool on)
        width: 380; height: Math.max(28, tgLbl.implicitHeight)
        Text { id: tgLbl; text: tg.label; font.family: uiFont; font.pixelSize: 14; color: Theme.text
               width: tg.width - 56; wrapMode: Text.WordWrap; anchors.verticalCenter: parent.verticalCenter }
        Rectangle {
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            width: 40; height: 22; radius: 11
            color: tg.checked ? Theme.accent : Theme.line
            Rectangle {
                width: 16; height: 16; radius: 8; y: 3
                x: tg.checked ? parent.width - width - 3 : 3
                color: tg.checked ? Theme.accentInk : Theme.muted
                Behavior on x { NumberAnimation { duration: 100 } }
            }
            HoverHandler { cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: tg.toggled(!tg.checked) }
        }
    }

    // ---------- segmented choice ----------
    component Choice : Column {
        id: ch
        property string label
        property var options: []        // [{ text, value }]
        property var current
        signal chosen(var value)
        width: 380; spacing: 8
        Text { text: ch.label; font.family: uiFont; font.pixelSize: 14; color: Theme.text }
        Row {
            spacing: 8
            Repeater {
                model: ch.options
                delegate: Rectangle {
                    required property var modelData
                    readonly property bool on: ch.current === modelData.value
                    width: Math.max(44, optLbl.implicitWidth + 24); height: 30; radius: 15
                    color: on ? Theme.accent : Theme.surface2
                    Text { id: optLbl; anchors.centerIn: parent; text: modelData.text; font.family: uiFont; font.pixelSize: 13
                           color: parent.on ? Theme.accentInk : Theme.text; font.weight: parent.on ? Font.DemiBold : Font.Normal }
                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: ch.chosen(modelData.value) }
                }
            }
        }
    }

    // ---------- content ----------
    Item {
        anchors { top: tabs.bottom; left: parent.left; right: parent.right; bottom: parent.bottom; topMargin: 10 }

        // Point & Scroll / Lighting
        Flickable {
            visible: root.tab === 0
            anchors.fill: parent
            contentHeight: pointCol.height + 60
            clip: true
            boundsBehavior: Flickable.StopAtBounds
        Column {
            id: pointCol
            x: 40; y: 30
            spacing: 30

            // mouse: DPI + pointer + scroll
            Setting {
                visible: root.isMouse && !!root.dev.dpi
                label: "Pointer sensitivity (DPI)"; suffix: " DPI"
                from: root.dev.dpi ? root.dev.dpi.min : 200
                to:   root.dev.dpi ? root.dev.dpi.max : 8000
                step: root.dev.dpi && root.dev.dpi.step ? root.dev.dpi.step : 1
                value: root.dev.dpi ? root.dev.dpi.current : 1000
                onCommitted: function(v){ agent.updateCurrent({ "dpi": { "current": Math.round(v) } }); }
            }
            Setting {
                visible: root.isMouse && root.dev.pointerSpeed !== undefined
                label: "Pointer speed"
                from: 0; to: 10; value: root.dev.pointerSpeed || 0
                onCommitted: function(v){ agent.updateCurrent({ "pointerSpeed": Math.round(v) }); }
            }
            Setting {
                visible: root.isMouse && root.dev.scrollSpeed !== undefined
                label: "Scroll speed"
                from: 0; to: 10; value: root.dev.scrollSpeed || 0
                onCommitted: function(v){ agent.updateCurrent({ "scrollSpeed": Math.round(v) }); }
            }

            // wheel: ratchet / free spin and SmartShift (0x2110 / 0x2111)
            Choice {
                visible: !!root.dev.wheel
                label: "Scroll wheel mode"
                options: [ { text: "Ratchet", value: "ratchet" }, { text: "Free spin", value: "freespin" } ]
                current: root.dev.wheel ? root.dev.wheel.mode : ""
                onChosen: function(v){ agent.updateCurrent({ "wheel": { "mode": v } }); }
            }
            Toggle {
                visible: !!root.dev.wheel
                label: "SmartShift (switch to free spin on fast scroll)"
                checked: !!(root.dev.wheel && root.dev.wheel.smartShift)
                onToggled: function(on){ agent.updateCurrent({ "wheel": { "smartShift": on } }); }
            }
            Setting {
                visible: !!root.dev.wheel && root.dev.wheel.smartShift
                label: "SmartShift sensitivity"
                from: 1; to: 50; value: root.dev.wheel ? root.dev.wheel.sensitivity : 10
                onCommitted: function(v){ agent.updateCurrent({ "wheel": { "sensitivity": Math.round(v) } }); }
            }
            Setting {
                visible: !!root.dev.wheel && root.dev.wheel.tunable
                label: "Wheel force"; suffix: " %"
                from: 1; to: root.dev.wheel && root.dev.wheel.maxTorque ? root.dev.wheel.maxTorque : 100
                value: root.dev.wheel && root.dev.wheel.torque ? root.dev.wheel.torque : 50
                onCommitted: function(v){ agent.updateCurrent({ "wheel": { "torque": Math.round(v) } }); }
            }

            // scrolling: 0x2121
            Toggle {
                visible: !!root.dev.scroll && root.dev.scroll.hiRes !== undefined
                label: "Smooth scrolling (high resolution)"
                checked: !!(root.dev.scroll && root.dev.scroll.hiRes)
                onToggled: function(on){ agent.updateCurrent({ "scroll": { "hiRes": on } }); }
            }
            Toggle {
                visible: !!root.dev.scroll
                label: "Reverse scroll direction"
                checked: !!(root.dev.scroll && root.dev.scroll.inverted)
                onToggled: function(on){ agent.updateCurrent({ "scroll": { "inverted": on } }); }
            }

            // Easy-Switch: 0x1814
            Choice {
                visible: !!root.dev.hosts && root.dev.hosts.count > 1
                label: "Easy-Switch channel (switching moves the device to that computer)"
                options: {
                    var o = [];
                    var n = root.dev.hosts ? root.dev.hosts.count : 0;
                    for (var i = 0; i < n; ++i) o.push({ text: String(i + 1), value: i });
                    return o;
                }
                current: root.dev.hosts ? root.dev.hosts.current : -1
                onChosen: function(v){ agent.updateCurrent({ "hosts": { "current": v } }); }
            }

            // keyboard: backlight (0x1982 / 0x1983; the mock agent only sends level and max)
            Toggle {
                visible: !root.isMouse && !!root.dev.backlight && root.dev.backlight.enabled !== undefined
                label: "Backlight"
                checked: root.dev.backlight ? !!root.dev.backlight.enabled : false
                onToggled: function(on){ agent.updateCurrent({ "backlight": { "enabled": on } }); }
            }
            Setting {
                visible: !root.isMouse && !!root.dev.backlight && root.dev.backlight.max !== undefined
                         && root.dev.backlight.enabled !== false
                label: "Backlight brightness"
                from: 0; to: (root.dev.backlight && root.dev.backlight.max !== undefined ? root.dev.backlight.max : 100)
                value: root.dev.backlight && root.dev.backlight.level !== undefined ? root.dev.backlight.level : 0
                onCommitted: function(v){ agent.updateCurrent({ "backlight": { "level": Math.round(v) } }); }
            }
            Toggle {
                visible: !root.isMouse && !!root.dev.backlight && root.dev.backlight.handDetection !== undefined
                         && root.dev.backlight.enabled !== false
                label: "Hand detection"
                checked: root.dev.backlight ? !!root.dev.backlight.handDetection : false
                onToggled: function(on){ agent.updateCurrent({ "backlight": { "handDetection": on } }); }
            }

            // keyboard: Fn inversion (0x40A0 / 0x40A2 / 0x40A3)
            Toggle {
                visible: !root.isMouse && root.dev.fnInverted !== undefined
                label: "Fn inversion (swap the F1-F12 and media key functions)"
                checked: !!root.dev.fnInverted
                onToggled: function(on){ agent.updateCurrent({ "fnInverted": on }); }
            }
        }
        }

        // Buttons (scrolls: gesture directions add rows)
        Flickable {
            visible: root.tab === 1
            anchors.fill: parent
            contentHeight: btnCol.height + 40
            clip: true
            boundsBehavior: Flickable.StopAtBounds
        Column {
            id: btnCol
            x: 40; y: 20
            width: parent.width - 80
            Repeater {
                model: root.dev.buttons || []
                delegate: Column {
                  id: bcol
                  required property var modelData
                  width: parent.width
                  Rectangle {
                    property var modelData: bcol.modelData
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
                  // per-direction actions while the button is held and the mouse moves
                  Repeater {
                    model: bcol.modelData.action === "Gestures" && bcol.modelData.gestures ? root.gestureDirs : []
                    delegate: Rectangle {
                        required property var modelData
                        readonly property string act: bcol.modelData.gestures[modelData.key] || ""
                        width: bcol.width; height: 44
                        color: grow.hovered ? Theme.surface : "transparent"
                        Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.leftMargin: 32
                                    width: parent.width - 32; height: 1; color: Theme.line }
                        Text { anchors { left: parent.left; leftMargin: 36; verticalCenter: parent.verticalCenter }
                               text: modelData.label; font.family: uiFont; font.pixelSize: 14; color: Theme.text }
                        Row {
                            anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
                            spacing: 10
                            Text { text: act; font.family: uiFont; font.pixelSize: 13; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                            Text { text: Theme.ic.back; font.family: iconFont; font.pixelSize: 14; color: Theme.muted; rotation: 180; anchors.verticalCenter: parent.verticalCenter }
                        }
                        HoverHandler { id: grow; cursorShape: Qt.PointingHandCursor }
                        TapHandler {
                            onTapped: root.assigning = { gesture: true, id: bcol.modelData.id, direction: modelData.key,
                                                         label: bcol.modelData.label + " – " + modelData.label, action: act }
                        }
                    }
                  }
                }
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
        height: Math.min(560, 112 + root.dialogActions.length * 44)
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
                model: root.dialogActions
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
                    TapHandler {
                        onTapped: {
                            if (root.assigningGesture)
                                agent.setGestureAction(root.assigning.id, root.assigning.direction, modelData);
                            else
                                agent.setButtonAction(root.assigning.id, modelData);
                            root.assigning = null;
                        }
                    }
                }
            }
        }
    }
}
