import QtQuick
import QtQuick.Window
import QtQuick.Controls.Basic
import LogiNative

Window {
    id: win
    width: 1060; height: 640
    visible: true
    title: "Logi Options+ (native)"
    color: Theme.bg

    Component.onCompleted: if (autoLight) Theme.dark = false

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: homeComp
        pushEnter: Transition { PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 140 } }
        popEnter:  Transition { PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 140 } }
    }

    Component {
        id: homeComp
        HomeView { onOpenDevice: function(id) { agent.selectDevice(id); stack.push(deviceComp); } }
    }

    // test hook: auto-open a device when LOGIQT_OPEN is set
    Connections {
        target: agent
        function onDevicesChanged() {
            if (autoOpen && autoOpen.length > 0 && stack.depth === 1 && agent.devices.length > 0) {
                agent.selectDevice(autoOpen);
                stack.push(deviceComp);
            }
        }
    }
    Component {
        id: deviceComp
        DeviceView { onBack: stack.pop() }
    }
}
