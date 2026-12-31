// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// A color to choose.
Item {
    id: swatch
    property color tint
    property bool chosen: false
    property bool near: area.containsMouse
    property alias mouse: area
    signal clicked
    implicitWidth: Theme.px(24)
    implicitHeight: implicitWidth
    Accessible.role: Accessible.RadioButton
    Accessible.name: tint.toString()
    Accessible.checked: chosen
    Accessible.onPressAction: clicked()

    Rectangle {
        anchors.centerIn: parent
        width: swatch.width
        height: width
        radius: width / 2
        color: "transparent"
        border.width: 2
        border.color: swatch.chosen ? Theme.text : "transparent"
    }
    Rectangle {
        anchors.centerIn: parent
        width: swatch.width - 8
        height: width
        radius: width / 2
        color: swatch.tint
        border.color: Theme.dark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(0, 0, 0, 0.2)
        scale: swatch.near && !swatch.chosen ? 1.18 : 1
        Behavior on scale { NumberAnimation { duration: 90 * Theme.pace } }
    }
    MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; onClicked: swatch.clicked() }
}
