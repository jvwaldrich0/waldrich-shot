// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window
import WaldrichShot

// A picture that stays over the other windows.
Window {
    id: pin
    required property var image
    required property rect place
    property real zoom: 1
    title: Qt.application.displayName
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    color: "transparent"
    x: place.x
    y: place.y
    width: Math.max(24, Math.round(place.width * zoom))
    height: Math.max(24, Math.round(place.height * zoom))
    visible: true
    onClosing: destroy()
    Component.onCompleted: { Session.hold(1); requestActivate(); }
    Component.onDestruction: Session.hold(-1)

    function scaleTo(value) {
        zoom = Math.max(0.1, Math.min(6, value));
        if (Math.abs(zoom - 1) < 0.04)
            zoom = 1;
    }
    Frame { window: pin; radius: 3 }
    Picture { id: picture; anchors.fill: parent; image: pin.image }
    Rectangle { anchors.fill: parent; color: "transparent"; border.color: Qt.rgba(1, 1, 1, 0.25) }

    HoverHandler { id: over }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        cursorShape: Qt.SizeAllCursor
        onPressed: mouse => { if (mouse.button === Qt.LeftButton) pin.startSystemMove(); }
        onClicked: mouse => { if (mouse.button === Qt.MiddleButton) pin.close(); }
        onDoubleClicked: pin.close()
        onWheel: wheel => {
            const up = wheel.angleDelta.y > 0;
            if (wheel.modifiers & Qt.ControlModifier)
                pin.opacity = Math.max(0.2, Math.min(1, pin.opacity + (up ? 0.1 : -0.1)));
            else
                pin.scaleTo(pin.zoom * (up ? 1.08 : 1 / 1.08));
        }
    }
    Item {
        focus: true
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape)
                pin.close();
            else if (event.key === Qt.Key_0)
                pin.scaleTo(1);
            else if (event.modifiers & Qt.ControlModifier && event.key === Qt.Key_C)
                Session.copy(pin.image);
            else if (event.modifiers & Qt.ControlModifier && event.key === Qt.Key_S)
                Session.save(pin.image);
        }
    }
    Glass {
        stage: picture
        visible: opacity > 0 && pin.width > row.width + 46 && pin.height > height + 20
        opacity: over.hovered ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 120 * Theme.pace } }
        anchors { right: parent.right; top: parent.top; margins: 8 }
        width: row.width + 8
        height: Theme.px(36)
        Row {
            id: row
            anchors.centerIn: parent
            GlyphButton { glyph: "content-copy"; label: qsTr("Copy"); onClicked: Session.copy(pin.image) }
            GlyphButton { glyph: "save"; label: qsTr("Save"); onClicked: Session.save(pin.image) }
            GlyphButton { glyph: "close"; label: qsTr("Close"); danger: true; onClicked: pin.close() }
        }
    }
}
