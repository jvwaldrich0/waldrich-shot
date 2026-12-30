// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import WaldrichShot

// One window over each screen, and what is done with the area at the end.
QtObject {
    id: capture
    property bool aside: false // while another window asks something
    property var pending: null

    function finish(verb, board, area) {
        const image = verb === "quit" ? null : board.render(area);
        const at = Qt.rect(board.geometry.x + area.x, board.geometry.y + area.y, area.width, area.height);
        if (image)
            Session.rememberArea(board, area);
        if (verb === "saveAs") {
            pending = image;
            aside = true;
            Qt.callLater(saveAs);
            return;
        }
        Session.hold(1);
        Session.finish();
        if (verb === "accept")
            Session.accept(image, at);
        else if (verb === "copy")
            Session.copy(image);
        else if (verb === "save")
            Session.save(image);
        else if (verb === "pin")
            Session.pin(image, at);
        else if (verb === "openWith")
            Session.openWith(image);
        Session.hold(-1);
    }

    function saveAs() {
        const file = Session.askFile();
        if (file.toString() === "") { // back to the picture
            aside = false;
            return;
        }
        Session.hold(1);
        Session.finish();
        Session.saveTo(pending, file);
        Session.hold(-1);
    }

    property Instantiator screens: Instantiator {
        model: Session.boards
        Overlay {
            required property var modelData
            required property int index
            board: modelData
            screen: Qt.application.screens.find(s => s.name === modelData.objectName) ?? Qt.application.screens[0]
            shown: !capture.aside
            onFinished: (verb, area) => capture.finish(verb, board, area)
        }
    }
    property Connections pins: Connections {
        target: Session
        function onPinned(image, at) {
            pinned.createObject(null, { image: image, place: at });
        }
    }
    property Component pinned: Component { Pin {} }
}
