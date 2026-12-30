// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import WaldrichShot

// Glass over the picture. What is behind is blurred here, since the compositor doesn't see it.
Item {
    id: glass
    property Item stage // the picture, a Picture
    property rect lit // the part of it that isn't darkened
    property real dim: 0
    property real radius: height / 2
    readonly property point place: { // in the window, where the picture starts at 0, 0
        let x = 0, y = 0;
        for (let item = glass; item; item = item.parent) {
            x += item.x;
            y += item.y;
        }
        return Qt.point(x, y);
    }

    Frost {
        readonly property real middle: glass.place.y + glass.height / 2
        x: -spread
        y: -spread
        width: glass.width + 2 * spread
        height: glass.height + 2 * spread
        image: glass.stage?.image
        part: glass.stage && glass.stage.width > 0 ? Qt.rect(glass.place.x / glass.stage.width, glass.place.y / glass.stage.height, glass.width / glass.stage.width, glass.height / glass.stage.height) : Qt.rect(0, 0, 0, 0)
        shade: middle >= glass.lit.y && middle <= glass.lit.y + glass.lit.height && glass.lit.width > 0 ? 0 : glass.dim * 0.6
        radius: glass.radius
        tint: Theme.dark ? Qt.alpha(Qt.darker(Theme.palette.window, 1.5), 0.62) : Qt.alpha(Qt.lighter(Theme.palette.window, 1.03), 0.7)
        edge: Theme.dark ? Qt.rgba(1, 1, 1, 0.26) : Qt.rgba(1, 1, 1, 0.9)
    }
    MouseArea { // what is under it isn't touched
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.AllButtons
        onWheel: {}
    }
}
