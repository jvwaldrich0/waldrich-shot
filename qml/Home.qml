// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window
import Qt.labs.folderlistmodel
import WaldrichShot

// What to capture, and the last screenshots.
Window {
    id: window
    property bool settings: false
    readonly property bool filled: visibility === Window.Maximized || visibility === Window.FullScreen
    readonly property bool narrow: width < Theme.px(620)
    readonly property int margin: narrow ? 16 : 24
    function address(path) { return "file://" + path.split("/").map(encodeURIComponent).join("/"); }
    function capture(command) {
        const options = [command];
        if (command !== "gui")
            options.push("-c", "-p", config.folder + "/");
        Session.launch(options, config.delay);
        close();
    }

    flags: Qt.Window | Qt.FramelessWindowHint
    color: "transparent"
    title: Qt.application.displayName
    width: 860
    height: 620
    minimumWidth: Math.max(400, Theme.px(400))
    minimumHeight: Math.max(480, Math.min(Theme.px(480), Screen.desktopAvailableHeight * 0.9))
    visible: true
    onClosing: Session.hold(-1)
    Component.onCompleted: { Session.hold(1); options.open = settings; }

    Frame { id: frame; window: window; radius: 12 }
    Shortcut { sequences: [StandardKey.Close, StandardKey.Quit]; onActivated: window.close() }
    Shortcut { sequences: ["Return", "Ctrl+N"]; enabled: !options.open; onActivated: window.capture("gui") }
    Shortcut { sequence: "Escape"; enabled: !options.open; onActivated: window.close() }
    Shortcut { sequence: "Ctrl+,"; onActivated: options.open = true }

    Rectangle {
        anchors.fill: parent
        radius: window.filled ? 0 : 12
        color: Theme.glass(frame.blur)
        border.width: window.filled ? 0 : 1
        border.color: Theme.dark ? Qt.rgba(1, 1, 1, 0.13) : Qt.rgba(0, 0, 0, 0.1)
    }
    MouseArea { // the window moves from wherever there is nothing
        property point from
        anchors.fill: parent
        onPressed: mouse => from = Qt.point(mouse.x, mouse.y)
        onPositionChanged: mouse => {
            if (pressed && Math.hypot(mouse.x - from.x, mouse.y - from.y) > 5)
                window.startSystemMove();
        }
        onDoubleClicked: mouse => {
            if (mouse.y < 20 + Theme.px(28))
                window.filled ? window.showNormal() : window.showMaximized();
        }
    }
    WindowButtons { x: 18; y: 3.5 + Theme.px(14); window: window }
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 9 + Theme.px(6)
        text: window.title
        color: Theme.text
        font.pixelSize: Theme.px(13)
        font.weight: Font.DemiBold
    }
    GlyphButton { anchors { right: parent.right; rightMargin: 14; top: parent.top; topMargin: 10 } glyph: "settings"; label: qsTr("Settings"); key: "Ctrl+,"; onClicked: options.open = true }

    // ---- what to capture ----
    Row {
        id: modes
        readonly property var list: [
            { command: "gui", glyph: "region", name: qsTr("Area"), note: qsTr("Choose, draw and share") },
            { command: "screen", glyph: "screen", name: qsTr("Screen"), note: qsTr("Copies and saves it") }]
            .concat(Qt.application.screens.length > 1 ? [{ command: "full", glyph: "screens", name: qsTr("All screens"), note: qsTr("In a single picture") }] : [])
        x: window.margin
        y: 30 + Theme.px(28)
        width: parent.width - 2 * window.margin
        spacing: 12
        Repeater {
            model: modes.list
            Rectangle {
                id: mode
                required property var modelData
                required property int index
                readonly property bool main: index === 0
                width: (modes.width - (modes.list.length - 1) * modes.spacing) / modes.list.length
                height: Theme.px(window.narrow ? 104 : 92)
                radius: 18
                color: main ? (press.pressed ? Qt.darker(Theme.accent, 1.12) : press.containsMouse ? Qt.lighter(Theme.accent, 1.08) : Theme.accent) : press.pressed ? Theme.line : press.containsMouse ? Theme.hover : Theme.action
                border.width: activeFocus ? 2 : main ? 0 : 1
                border.color: activeFocus ? Theme.text : Theme.line
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: modelData.name
                Accessible.description: modelData.note
                Accessible.onPressAction: window.capture(modelData.command)
                Keys.onSpacePressed: window.capture(modelData.command)
                Rectangle {
                    id: badge
                    x: window.narrow ? 14 : 20
                    y: window.narrow ? 14 : (parent.height - height) / 2
                    width: Theme.px(window.narrow ? 36 : 48)
                    height: width
                    radius: window.narrow ? 11 : 14
                    color: mode.main ? Qt.alpha(Theme.accentText, 0.2) : Qt.alpha(Theme.accent, 0.18)
                    Glyph { anchors.centerIn: parent; name: mode.modelData.glyph; size: Theme.px(window.narrow ? 20 : 26); color: mode.main ? Theme.accentText : Theme.accent }
                }
                Column {
                    x: window.narrow ? 14 : badge.x + badge.width + 14
                    y: window.narrow ? 22 + badge.height : (parent.height - height) / 2
                    width: parent.width - x - 12
                    spacing: 2
                    Text { width: parent.width; elide: Text.ElideRight; text: mode.modelData.name; color: mode.main ? Theme.accentText : Theme.text; font.pixelSize: Theme.px(window.narrow ? 14 : 16); font.weight: Font.DemiBold }
                    Text { width: parent.width; elide: Text.ElideRight; text: mode.modelData.note; color: mode.main ? Qt.alpha(Theme.accentText, 0.8) : Theme.dim; font.pixelSize: Theme.px(window.narrow ? 11 : 12) }
                }
                MouseArea { id: press; anchors.fill: parent; hoverEnabled: true; onClicked: window.capture(mode.modelData.command) }
            }
        }
    }
    Row {
        id: wait
        x: window.margin + 2
        y: modes.y + modes.height + 14
        spacing: 8
        Glyph { anchors.verticalCenter: parent.verticalCenter; name: "timer"; size: Theme.px(17); color: Theme.dim }
        Text { visible: !window.narrow; anchors.verticalCenter: parent.verticalCenter; text: qsTr("Wait"); color: Theme.dim; font.pixelSize: Theme.px(12) }
        Chips {
            anchors.verticalCenter: parent.verticalCenter
            options: [{ value: 0, label: qsTr("None") }, { value: 2000, label: qsTr("%1 s").arg(2) }, { value: 5000, label: qsTr("%1 s").arg(5) }, { value: 10000, label: qsTr("%1 s").arg(10) }]
            value: config.delay
            onPicked: value => config.delay = value
        }
    }

    // ---- the last ones ----
    Text {
        id: heading
        x: window.margin + 2
        y: wait.y + wait.height + 20
        text: qsTr("Recent")
        color: Theme.text
        font.pixelSize: Theme.px(14)
        font.weight: Font.DemiBold
    }
    GlyphButton {
        anchors { right: parent.right; rightMargin: window.margin - 4; verticalCenter: heading.verticalCenter }
        visible: files.there
        glyph: "folder-open"
        label: qsTr("Open the folder")
        onClicked: Session.openFile(files.folder)
    }
    FolderListModel {
        id: files
        readonly property bool there: Session.isFolder(config.folder) // for one that doesn't exist it would show another
        folder: window.address(config.folder)
        nameFilters: ["*.png", "*.jpg", "*.jpeg", "*.webp"]
        caseSensitive: false
        showDirs: false
        sortField: FolderListModel.Time
    }
    GridView {
        id: grid
        readonly property int columns: Math.max(2, Math.floor(width / Theme.px(190)))
        x: window.margin - 6
        y: heading.y + heading.height + 8
        width: parent.width - 2 * x
        height: parent.height - y - 1
        bottomMargin: 14
        clip: true
        cellWidth: Math.floor(width / columns)
        cellHeight: Math.round(cellWidth * 0.62) + 12 + Theme.px(14)
        model: files.there ? files : null
        boundsBehavior: Flickable.StopAtBounds
        delegate: Item {
            id: cell
            required property string fileName
            required property url fileUrl
            required property date fileModified
            width: grid.cellWidth
            height: grid.cellHeight
            HoverHandler { id: over }
            Rectangle {
                id: card
                x: 6
                y: 4
                width: parent.width - 12
                height: parent.height - 20 - Theme.px(14)
                radius: 12
                color: Theme.action
                clip: true
                Image {
                    id: thumb
                    anchors.fill: parent
                    anchors.margins: 6
                    source: cell.fileUrl
                    sourceSize: Qt.size(480, 480)
                    asynchronous: true
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }
                Rectangle { anchors.fill: parent; radius: 12; color: over.hovered ? Theme.hover : "transparent"; border.color: over.hovered ? Qt.alpha(Theme.accent, 0.7) : Theme.line }
                MouseArea { anchors.fill: parent; onDoubleClicked: Session.openFile(cell.fileUrl) }
                Rectangle {
                    visible: over.hovered
                    anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 8 }
                    width: buttons.width + 8
                    height: Theme.px(34)
                    radius: height / 2
                    color: Theme.dark ? Qt.rgba(0.08, 0.08, 0.09, 0.92) : Qt.rgba(1, 1, 1, 0.95)
                    border.color: Theme.line
                    Row {
                        id: buttons
                        anchors.centerIn: parent
                        GlyphButton { glyph: "content-copy"; label: qsTr("Copy"); tipAbove: true; onClicked: Session.copyFile(cell.fileUrl) }
                        GlyphButton { glyph: "open-in-new"; label: qsTr("Open"); tipAbove: true; onClicked: Session.openFile(cell.fileUrl) }
                        GlyphButton { glyph: "folder-open"; label: qsTr("Show in the folder"); tipAbove: true; onClicked: Session.showInFolder(cell.fileUrl) }
                        GlyphButton { glyph: "delete"; label: qsTr("Move to the trash"); tipAbove: true; danger: true; onClicked: Session.trash(cell.fileUrl) }
                    }
                }
            }
            Text {
                anchors { left: card.left; right: card.right; leftMargin: 4; rightMargin: 4; top: card.bottom; topMargin: 6 }
                elide: Text.ElideMiddle
                horizontalAlignment: Text.AlignHCenter
                text: Qt.formatDateTime(cell.fileModified, Qt.locale(), Locale.ShortFormat)
                color: Theme.dim
                font.pixelSize: Theme.px(11)
            }
        }
    }
    Column {
        visible: !files.there || files.status === FolderListModel.Ready && files.count === 0
        anchors.horizontalCenter: parent.horizontalCenter
        y: grid.y + (grid.height - height) / 2 - 10
        width: Math.min(Theme.px(300), parent.width - 48)
        spacing: 8
        Glyph { anchors.horizontalCenter: parent.horizontalCenter; name: "image"; size: Theme.px(44); color: Theme.faint }
        Text { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; text: qsTr("The screenshots that you save are shown here"); color: Theme.dim; font.pixelSize: Theme.px(13) }
    }

    SettingsSheet { id: options }

    Repeater { // the edges resize the window
        model: window.filled ? [] : [Qt.LeftEdge, Qt.RightEdge, Qt.TopEdge, Qt.BottomEdge, Qt.TopEdge | Qt.LeftEdge, Qt.TopEdge | Qt.RightEdge, Qt.BottomEdge | Qt.LeftEdge, Qt.BottomEdge | Qt.RightEdge]
        MouseArea {
            required property int modelData
            readonly property bool atLeft: modelData & Qt.LeftEdge
            readonly property bool atRight: modelData & Qt.RightEdge
            readonly property bool atTop: modelData & Qt.TopEdge
            readonly property bool atBottom: modelData & Qt.BottomEdge
            readonly property bool corner: (atLeft || atRight) && (atTop || atBottom)
            readonly property int thick: corner ? 10 : 5
            x: atRight ? window.width - thick : atLeft ? 0 : 10
            y: atBottom ? window.height - thick : atTop ? 0 : 10
            width: atLeft || atRight ? thick : window.width - 20
            height: atTop || atBottom ? thick : window.height - 20
            cursorShape: !corner ? (atLeft || atRight ? Qt.SizeHorCursor : Qt.SizeVerCursor) : atLeft === atTop ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
            onPressed: window.startSystemResize(modelData)
        }
    }
}
