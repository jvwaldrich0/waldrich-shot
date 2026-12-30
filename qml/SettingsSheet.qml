// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import WaldrichShot

Sheet {
    id: sheet
    title: qsTr("Settings")
    glyph: "settings"
    light: true
    cardWidth: 440
    onAccepted: open = false
    function choose() {
        const folder = Session.askFolder();
        if (folder !== "")
            config.folder = folder;
    }

    Item {
        width: parent.width
        height: 40
        TextBox {
            width: parent.width - 48
            label: qsTr("Folder")
            text: config.folder
            onEdited: if (text.startsWith("/")) config.folder = text.length > 1 ? text.replace(/\/+$/, "") : text
        }
        GlyphButton { anchors.right: parent.right; implicitWidth: 40; glyphSize: 19; glyph: "folder-open"; label: qsTr("Choose the folder"); onClicked: sheet.choose() }
    }
    Column {
        width: parent.width
        spacing: 4
        TextBox { width: parent.width; label: qsTr("Name of the files"); text: config.pattern; onEdited: config.pattern = text }
        Text {
            x: 12
            width: parent.width - 24
            elide: Text.ElideMiddle
            text: { config.pattern; return Session.fileName() + "." + config.format; }
            textFormat: Text.PlainText
            color: Theme.dim
            font.pixelSize: 11
        }
    }
    Item {
        width: parent.width
        height: 32
        Text { anchors.verticalCenter: parent.verticalCenter; text: qsTr("Format"); color: Theme.text; font.pixelSize: 13 }
        Chips {
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            options: [{ value: "png", label: "PNG" }, { value: "jpg", label: "JPG" }, { value: "webp", label: "WebP" }]
            value: config.format
            onPicked: value => config.format = value
        }
    }
    Item {
        width: parent.width
        height: 32
        Text { anchors.verticalCenter: parent.verticalCenter; text: qsTr("Darkness around the area"); color: Theme.text; font.pixelSize: 13 }
        Slide { anchors { right: parent.right; verticalCenter: parent.verticalCenter } width: 140; label: qsTr("Darkness around the area"); from: 0.1; to: 0.85; value: config.dim; onMoved: value => config.dim = value }
    }
    Toggle { width: parent.width; label: qsTr("Also save what is copied"); on: config.saveOnCopy; onToggled: on => config.saveOnCopy = on }
    Toggle { width: parent.width; label: qsTr("Show notifications"); on: config.notify; onToggled: on => config.notify = on }

    buttons: [
        PillButton { glyph: "keyboard"; text: qsTr("Shortcuts"); onClicked: Session.openShortcuts() },
        PillButton { text: qsTr("Done"); primary: true; onClicked: sheet.open = false }
    ]
}
