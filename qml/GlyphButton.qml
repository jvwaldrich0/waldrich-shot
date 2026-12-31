// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Item {
    id: button
    property string glyph
    property string label // what it does, also for screen readers
    property string key // its shortcut
    property bool active: false
    property bool primary: false
    property bool danger: false
    property bool tipAbove: false
    property real glyphSize: Math.round(implicitWidth * 0.58)
    signal clicked
    opacity: enabled ? 1 : 0.32
    implicitWidth: Theme.px(28)
    implicitHeight: implicitWidth
    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.onPressAction: clicked()

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: button.primary ? (area.pressed ? Qt.darker(Theme.accent, 1.15) : area.containsMouse ? Qt.lighter(Theme.accent, 1.1) : Theme.accent)
            : button.active ? Qt.alpha(Theme.accent, 0.3)
            : area.containsMouse ? (button.danger ? Qt.alpha(Theme.danger, 0.2) : area.pressed ? Theme.line : Theme.hover) : "transparent"
        Behavior on color { ColorAnimation { duration: 90 * Theme.pace } }
    }
    Glyph {
        anchors.centerIn: parent
        name: button.glyph
        size: button.glyphSize
        color: button.primary ? Theme.accentText : button.active ? (Theme.dark ? Qt.lighter(Theme.accent, 1.35) : Theme.accent)
            : button.danger && area.containsMouse ? Theme.danger : area.containsMouse ? Theme.text : Qt.alpha(Theme.text, 0.78)
        scale: area.pressed ? 0.9 : 1
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
    Tip { shown: area.containsMouse && !area.pressed; above: button.tipAbove; text: button.key ? button.label + "  " + button.key : button.label }
}
