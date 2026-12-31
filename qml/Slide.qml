// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Picks a value between two.
Item {
    id: slide
    property real from: 0
    property real to: 1
    property real value: 0
    property real curve: 1 // over 1, small values have more room
    property string label
    signal moved(real value)
    signal settled
    readonly property real part: Math.pow(Math.max(0, Math.min(1, (value - from) / (to - from))), 1 / curve)
    implicitWidth: Theme.px(120)
    implicitHeight: Theme.px(28)
    Accessible.role: Accessible.Slider
    Accessible.name: label

    Rectangle {
        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter }
        height: 4
        radius: 2
        color: Theme.dark ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(0, 0, 0, 0.14)
        Rectangle { width: knob.x + knob.width / 2; height: parent.height; radius: 2; color: Theme.accent }
    }
    Rectangle {
        id: knob
        x: slide.part * (slide.width - width)
        anchors.verticalCenter: parent.verticalCenter
        width: Theme.px(16)
        height: width
        radius: width / 2
        color: "#ffffff"
        border.color: Qt.rgba(0, 0, 0, 0.18)
        scale: area.pressed ? 1.12 : 1
        Behavior on scale { NumberAnimation { duration: 90 * Theme.pace } }
    }
    MouseArea {
        id: area
        anchors.fill: parent
        onPressed: mouse => set(mouse.x)
        onPositionChanged: mouse => set(mouse.x)
        onReleased: slide.settled()
        function set(x) {
            const part = Math.max(0, Math.min(1, (x - knob.width / 2) / (slide.width - knob.width)));
            slide.moved(slide.from + Math.pow(part, slide.curve) * (slide.to - slide.from));
        }
    }
}
