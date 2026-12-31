// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Something that is on or off, with its name in front.
Item {
    id: toggle
    property string label
    property string note
    property bool on: false
    signal toggled(bool on)
    implicitHeight: Theme.px(40)
    activeFocusOnTab: true
    Accessible.role: Accessible.CheckBox
    Accessible.name: label
    Accessible.checked: on
    Accessible.onPressAction: toggled(!on)
    Keys.onSpacePressed: toggled(!on)

    Column {
        anchors { left: parent.left; right: track.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
        spacing: 1
        Text { width: parent.width; elide: Text.ElideRight; text: toggle.label; color: Theme.text; font.pixelSize: Theme.px(13) }
        Text { visible: text !== ""; width: parent.width; elide: Text.ElideRight; text: toggle.note; color: Theme.dim; font.pixelSize: Theme.px(11) }
    }
    Rectangle {
        id: track
        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        width: 38
        height: 22
        radius: 11
        color: toggle.on ? Theme.accent : Theme.dark ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(0, 0, 0, 0.16)
        border.width: toggle.activeFocus ? 1.5 : 0
        border.color: Theme.text
        Behavior on color { ColorAnimation { duration: 120 * Theme.pace } }
        Rectangle {
            x: toggle.on ? 18 : 2
            y: 2
            width: 18
            height: 18
            radius: 9
            color: "#ffffff"
            Behavior on x { NumberAnimation { duration: 120 * Theme.pace; easing.type: Easing.OutCubic } }
        }
    }
    MouseArea { anchors.fill: parent; onClicked: toggle.toggled(!toggle.on) }
}
