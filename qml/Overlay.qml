// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window
import WaldrichShot

// The picture of a screen, over it. Here the area is chosen and drawn on.
Window {
    id: overlay
    required property Board board
    property bool shown: true
    signal finished(string verb, rect area)

    property rect area: Qt.rect(0, 0, 0, 0)
    property int tool: -1
    property string action // what the mouse is doing: choose, move, resize, draw, shape
    property bool picking: false // a color from the picture
    property bool bare: false // without the bars
    property int editing: -1 // the text that is being changed, or -1 for a new one
    readonly property bool mine: Session.current === board
    readonly property bool chosen: area.width > 0 && action !== "choose"
    readonly property rect hovered: {
        if (area.width > 0 || !pointer.containsMouse || !mine)
            return Qt.rect(0, 0, 0, 0);
        const x = pointer.mouseX, y = pointer.mouseY;
        return board.windows.find(w => x >= w.x && y >= w.y && x < w.x + w.width && y < w.y + w.height) ?? Qt.rect(0, 0, 0, 0);
    }
    readonly property rect lit: area.width > 0 ? area : hovered
    readonly property rect whole: Qt.rect(0, 0, width, height)
    // what the options are about
    readonly property int kind: board.selected >= 0 ? board.style.kind ?? -1 : tool

    title: Qt.application.displayName
    color: "black"
    x: board.geometry.x
    y: board.geometry.y
    width: board.geometry.width
    height: board.geometry.height
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | (Session.x11 ? Qt.BypassWindowManagerHint : Qt.Window)
    visibility: !shown ? Window.Hidden : Session.x11 ? Window.Windowed : Window.FullScreen
    onMineChanged: if (!mine) clear()
    onShownChanged: if (shown) focusing.tries = 0
    Component.onCompleted: if (mine && Session.startArea.width > 0) area = Session.startArea

    Timer { // the window has to be there before it can have the keyboard
        id: focusing
        property int tries: 0
        interval: 30
        repeat: true
        running: overlay.shown && overlay.mine && !overlay.active && tries < 40
        onTriggered: { ++tries; overlay.requestActivate(); }
    }

    // ---- the area ----
    function snap(value) { return Math.round(value * board.ratio) / board.ratio; }
    function between(ax, ay, bx, by) {
        const clamp = (v, max) => Math.max(0, Math.min(max, v));
        const x = snap(clamp(Math.min(ax, bx), width)), y = snap(clamp(Math.min(ay, by), height));
        return Qt.rect(x, y, snap(clamp(Math.max(ax, bx), width)) - x, snap(clamp(Math.max(ay, by), height)) - y);
    }
    function clear() {
        writer.commit();
        area = Qt.rect(0, 0, 0, 0);
        tool = -1;
        picking = false;
        board.select(-1);
    }
    function shift(dx, dy) {
        area = Qt.rect(snap(Math.max(0, Math.min(width - area.width, area.x + dx))), snap(Math.max(0, Math.min(height - area.height, area.y + dy))), area.width, area.height);
    }
    function grow(left, top, right, bottom) {
        const l = area.x + left, t = area.y + top, r = area.x + area.width + right, b = area.y + area.height + bottom;
        if (r - l >= 1 && b - t >= 1)
            area = between(l, t, r, b);
    }
    function edges(x, y) { // which sides are near: 1 left, 2 right, 4 top, 8 bottom
        if (!chosen)
            return 0;
        const r = area.x + area.width, b = area.y + area.height, near = 8;
        if (x < area.x - near || x > r + near || y < area.y - near || y > b + near)
            return 0;
        const left = Math.abs(x - area.x), right = Math.abs(x - r), top = Math.abs(y - area.y), bottom = Math.abs(y - b);
        return (left < near && left <= right ? 1 : right < near ? 2 : 0) | (top < near && top <= bottom ? 4 : bottom < near ? 8 : 0);
    }
    function inside(x, y) { return x >= area.x && y >= area.y && x <= area.x + area.width && y <= area.y + area.height; }

    // ---- what is drawn ----
    function style(kind) {
        const size = Tools.sizes(kind);
        return { color: Qt.color(config.color), size: size ? config[size.key] : 1, filled: config.filled, bold: config.bold, italic: config.italic };
    }
    function restyle(change) { // of what is selected, and of what comes next
        const size = Tools.sizes(kind);
        for (const key in change) {
            if (key === "color")
                config.color = change.color.toString();
            else if (key === "size")
                config[size.key] = change.size;
            else
                config[key] = change[key];
        }
        board.restyle(change);
    }
    function look(key) { // how it is now
        if (board.selected >= 0)
            return board.style[key];
        return key === "color" ? Qt.color(config.color) : key === "size" ? config[Tools.sizes(kind)?.key ?? "strokeSize"] : config[key];
    }
    function resize(steps) {
        const range = Tools.sizes(kind);
        if (!range)
            return;
        const now = look("size"), by = Math.max(1, Math.round(now * 0.08));
        restyle({ size: Math.max(range.from, Math.min(range.to, Math.round(now) + steps * by)) });
    }
    function choose(kind) {
        writer.commit();
        board.select(-1);
        picking = false;
        tool = tool === kind ? -1 : kind;
    }
    function write(index, x, y) {
        writer.commit();
        writer.start(index, x, y);
    }
    function run(verb) {
        writer.commit();
        board.select(-1);
        if (verb !== "quit" && area.width <= 0)
            area = whole;
        finished(verb, area);
    }

    function pressKey(event) {
        const ctrl = event.modifiers & Qt.ControlModifier, shift = event.modifiers & Qt.ShiftModifier, key = event.key;
        const arrows = { [Qt.Key_Left]: [-1, 0], [Qt.Key_Right]: [1, 0], [Qt.Key_Up]: [0, -1], [Qt.Key_Down]: [0, 1] }[key];
        event.accepted = true;
        if (key === Qt.Key_Escape) {
            if (ring.visible)
                ring.visible = false;
            else if (mixer.visible)
                mixer.visible = false;
            else if (picking)
                picking = false;
            else if (board.selected >= 0)
                board.select(-1);
            else if (tool >= 0)
                tool = -1;
            else
                run("quit");
        } else if (arrows) {
            const [dx, dy] = arrows.map(v => v / board.ratio);
            if (board.selected >= 0)
                board.move(Qt.point(arrows[0] * (shift ? 10 : 1), arrows[1] * (shift ? 10 : 1)));
            else if (!chosen)
                event.accepted = false;
            else if (ctrl && shift) // both sides
                grow(-dx, dy, dx, -dy);
            else if (shift)
                grow(0, 0, dx, dy);
            else
                overlay.shift(dx, dy);
        } else if (ctrl) {
            if (key === Qt.Key_C) run("copy");
            else if (key === Qt.Key_S) run(shift ? "saveAs" : "save");
            else if (key === Qt.Key_P) run("pin");
            else if (key === Qt.Key_O) run("openWith");
            else if (key === Qt.Key_Q) run("quit");
            else if (key === Qt.Key_Z) shift ? board.redo() : board.undo();
            else if (key === Qt.Key_Y) board.redo();
            else if (key === Qt.Key_A) area = whole;
            else if (key === Qt.Key_Backspace) clear();
            else event.accepted = false;
        } else if (key === Qt.Key_Return || key === Qt.Key_Enter) {
            run("accept");
        } else if (key === Qt.Key_Delete || key === Qt.Key_Backspace) {
            board.remove();
        } else if (key === Qt.Key_Space) {
            bare = !bare;
        } else if (key === Qt.Key_G) {
            if (chosen) picking = !picking;
        } else if (key === Qt.Key_V) {
            if (tool >= 0) choose(tool);
        } else if (key === Qt.Key_F) {
            if (Tools.filled(kind)) restyle({ filled: !look("filled") });
        } else if (key === Qt.Key_Plus || key === Qt.Key_Minus) {
            resize(key === Qt.Key_Plus ? 1 : -1);
        } else if (chosen && (key === Qt.Key_S || key === Qt.Key_R)) { // the empty and the filled one, as in Flameshot
            const filled = key === Qt.Key_R, same = tool === Tool.Box && config.filled === filled;
            config.filled = filled;
            if (same || tool !== Tool.Box) choose(Tool.Box);
        } else {
            const found = Tools.list.find(t => t.key === event.text.toUpperCase());
            if (found && chosen)
                choose(found.kind);
            else
                event.accepted = false;
        }
    }

    // ---- the picture ----
    Item {
        id: stage
        anchors.fill: parent
        Picture { id: picture; anchors.fill: parent; image: overlay.board.image }
        Repeater {
            model: overlay.board
            Ink {
                required index
                board: overlay.board
                visible: overlay.editing !== index
            }
        }
        component Shade: Rectangle {
            color: "#000000"
            opacity: config.dim
        }
        Shade { width: parent.width; height: overlay.lit.y }
        Shade { y: overlay.lit.y; width: overlay.lit.x; height: overlay.lit.height }
        Shade { x: overlay.lit.x + overlay.lit.width; y: overlay.lit.y; width: parent.width - x; height: overlay.lit.height }
        Shade { y: overlay.lit.y + overlay.lit.height; width: parent.width; height: parent.height - y }
    }

    MouseArea {
        id: pointer
        property point from
        property point last
        property rect before
        property int sides: 0
        property bool moved: false
        readonly property int over: containsMouse && action === "" ? overlay.edges(mouseX, mouseY) : 0
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: {
            if (overlay.picking || !overlay.chosen)
                return Qt.CrossCursor;
            const near = overlay.action === "resize" ? sides : overlay.action === "" ? over : 0;
            if (near === 1 || near === 2)
                return Qt.SizeHorCursor;
            if (near === 4 || near === 8)
                return Qt.SizeVerCursor;
            if (near === 5 || near === 10)
                return Qt.SizeFDiagCursor;
            if (near === 6 || near === 9)
                return Qt.SizeBDiagCursor;
            if (overlay.tool === Tool.Text)
                return Qt.IBeamCursor;
            if (overlay.tool >= 0 || !overlay.inside(mouseX, mouseY))
                return Qt.CrossCursor;
            return overlay.board.count >= 0 && overlay.board.hit(Qt.point(mouseX, mouseY)) >= 0 ? Qt.PointingHandCursor : Qt.SizeAllCursor;
        }

        onPressed: mouse => {
            const x = mouse.x, y = mouse.y, at = Qt.point(x, y);
            const wrote = writer.visible;
            writer.commit();
            keys.forceActiveFocus();
            if (!overlay.active)
                overlay.requestActivate();
            from = last = at;
            moved = false;
            if (ring.visible) {
                ring.pick(x, y);
                return;
            }
            if (mixer.visible) {
                mixer.visible = false;
                return;
            }
            if (mouse.button === Qt.RightButton) {
                if (overlay.chosen && !overlay.picking)
                    ring.show(x, y);
                overlay.picking = false;
                return;
            }
            if (overlay.picking) {
                overlay.restyle({ color: overlay.board.colorAt(at) });
                overlay.picking = false;
                return;
            }
            Session.current = overlay.board;
            before = overlay.area;
            if (!overlay.chosen) {
                overlay.action = "choose";
                return;
            }
            sides = overlay.edges(x, y);
            if (sides) {
                overlay.action = "resize";
            } else if (overlay.tool === Tool.Text) {
                const hit = overlay.board.hit(at);
                overlay.board.select(hit);
                if (hit >= 0 && overlay.board.style.kind === Tool.Text) {
                    overlay.write(hit, 0, 0);
                } else {
                    overlay.board.select(-1);
                    if (!wrote) // the first click only ends the other text
                        overlay.write(-1, x, y - config.textSize * 0.7);
                }
            } else if (overlay.tool >= 0) {
                overlay.board.begin(overlay.tool, at, overlay.style(overlay.tool));
                overlay.action = "draw";
            } else {
                const hit = overlay.board.hit(at);
                overlay.board.select(hit);
                overlay.action = hit >= 0 ? "shape" : overlay.inside(x, y) ? "move" : "choose";
            }
        }
        onPositionChanged: mouse => {
            if (ring.visible)
                ring.aim(mouse.x, mouse.y);
            if (overlay.action === "")
                return;
            const x = mouse.x, y = mouse.y, dx = x - from.x, dy = y - from.y;
            if (!moved && Math.abs(dx) + Math.abs(dy) < 4)
                return;
            moved = true;
            const straight = mouse.modifiers & (Qt.ControlModifier | Qt.ShiftModifier);
            if (overlay.action === "choose") {
                overlay.area = overlay.between(from.x, from.y, x, y);
            } else if (overlay.action === "move") {
                overlay.area = before;
                overlay.shift(dx, dy);
            } else if (overlay.action === "resize") {
                const both = mouse.modifiers & Qt.ShiftModifier;
                let l = before.x, t = before.y, r = l + before.width, b = t + before.height;
                if (sides & 1) { l += dx; if (both) r -= dx; }
                if (sides & 2) { r += dx; if (both) l -= dx; }
                if (sides & 4) { t += dy; if (both) b -= dy; }
                if (sides & 8) { b += dy; if (both) t -= dy; }
                const next = overlay.between(l, t, r, b);
                if (next.width > 0 && next.height > 0)
                    overlay.area = next;
            } else if (overlay.action === "draw") {
                overlay.board.drag(Qt.point(x, y), !!straight);
            } else if (overlay.action === "shape") {
                overlay.board.move(Qt.point(x - last.x, y - last.y));
                last = Qt.point(x, y);
            }
        }
        onReleased: mouse => {
            if (mouse.button === Qt.RightButton) {
                if (ring.visible && Math.hypot(mouse.x - from.x, mouse.y - from.y) > 24)
                    ring.pick(mouse.x, mouse.y);
                return;
            }
            const did = overlay.action;
            overlay.action = "";
            if (did === "choose") {
                if (!moved && before.width > 0) // a click outside of the area leaves it as it was
                    return;
                if (!moved || overlay.area.width <= 0 || overlay.area.height <= 0) {
                    overlay.area = Qt.rect(0, 0, 0, 0);
                    overlay.area = overlay.hovered.width > 0 ? overlay.hovered : overlay.whole;
                }
                config.hint = false;
                if (Session.acceptAtOnce)
                    overlay.run("accept");
            } else if (did === "draw") {
                overlay.board.end();
            } else if (did === "shape") {
                overlay.board.settle();
            }
        }
        onDoubleClicked: mouse => {
            if (overlay.board.selected >= 0 && overlay.board.style.kind === Tool.Text)
                overlay.write(overlay.board.selected, 0, 0);
            else if (overlay.chosen && overlay.tool < 0 && overlay.board.selected < 0 && overlay.inside(mouse.x, mouse.y))
                overlay.run("accept");
        }
        onWheel: wheel => {
            if (overlay.kind >= 0)
                overlay.resize(wheel.angleDelta.y > 0 ? 1 : -1);
        }
    }

    Item {
        id: keys
        focus: true
        Keys.onPressed: event => overlay.pressKey(event)
    }

    // ---- around the area ----
    Item {
        visible: overlay.lit.width > 0
        x: overlay.lit.x
        y: overlay.lit.y
        width: overlay.lit.width
        height: overlay.lit.height
        Rectangle {
            anchors.fill: parent
            anchors.margins: -1.5
            color: "transparent"
            border.width: 1.5
            border.color: overlay.area.width > 0 ? Theme.accent : Qt.alpha(Theme.accent, 0.8)
        }
        Repeater { // the handles
            model: overlay.chosen && overlay.action !== "draw" ? [[0, 0], [0.5, 0], [1, 0], [0, 0.5], [1, 0.5], [0, 1], [0.5, 1], [1, 1]] : []
            Rectangle {
                required property var modelData
                readonly property bool side: modelData[0] === 0.5 || modelData[1] === 0.5
                visible: !side || (modelData[0] === 0.5 ? parent.width : parent.height) > 60
                width: side ? (modelData[0] === 0.5 ? 22 : 6) : 11
                height: side ? (modelData[0] === 0.5 ? 6 : 22) : 11
                radius: Math.min(width, height) / 2
                x: modelData[0] * parent.width - width / 2
                y: modelData[1] * parent.height - height / 2
                color: "#ffffff"
                border.width: 1.5
                border.color: Theme.accent
            }
        }
    }
    Rectangle { // around the shape that is selected
        readonly property rect around: {
            overlay.board.style; pointer.last; overlay.board.canUndo;
            return overlay.board.area(overlay.board.selected);
        }
        visible: overlay.board.selected >= 0 && !writer.visible
        x: around.x - 4
        y: around.y - 4
        width: around.width + 8
        height: around.height + 8
        radius: 8
        color: "transparent"
        border.width: 1.5
        border.color: Qt.alpha(Theme.accent, 0.9)
    }

    Glass { // its size in pixels
        id: measure
        stage: picture; lit: overlay.lit; dim: config.dim
        visible: overlay.lit.width > 0 && !overlay.bare
        width: numbers.implicitWidth + 22
        height: Theme.px(26)
        x: Math.max(8, Math.min(overlay.width - width - 8, overlay.lit.x))
        y: overlay.lit.y >= 14 + height && !dock.above ? overlay.lit.y - 10 - height : overlay.lit.y + 10
        Text {
            id: numbers
            anchors.centerIn: parent
            text: Math.round(overlay.lit.width * overlay.board.ratio) + " × " + Math.round(overlay.lit.height * overlay.board.ratio)
            color: Theme.text
            font.pixelSize: Theme.px(12)
            font.weight: Font.Medium
            font.features: ({ "tnum": 1 })
        }
    }

    // ---- text that is being written ----
    TextEdit {
        id: writer
        property bool styled: visible
        visible: false
        color: overlay.look("color") ?? "red"
        font.pixelSize: Math.max(1, Math.round(overlay.look("size") ?? 20))
        font.weight: overlay.look("bold") ? Font.Bold : Font.Medium
        font.italic: overlay.look("italic") ?? false
        font.hintingPreference: Font.PreferNoHinting
        selectByMouse: true
        selectionColor: Qt.alpha(Theme.accent, 0.5)
        Keys.onPressed: event => {
            const done = event.key === Qt.Key_Escape || (event.modifiers & Qt.ControlModifier && (event.key === Qt.Key_Return || event.key === Qt.Key_Enter));
            if (done)
                commit();
            event.accepted = done;
        }
        function start(index, x, y) {
            if (index >= 0)
                overlay.board.select(index);
            overlay.editing = index;
            const at = index >= 0 ? overlay.board.style.point : Qt.point(x, y);
            writer.x = at.x;
            writer.y = at.y;
            text = index >= 0 ? overlay.board.style.text : "";
            visible = true;
            cursorPosition = length;
            forceActiveFocus();
        }
        function commit() {
            if (!visible)
                return;
            visible = false;
            const index = overlay.editing;
            overlay.editing = -1;
            overlay.board.put(index, text, Qt.point(x, y), overlay.style(Tool.Text));
            if (index >= 0)
                overlay.board.select(-1);
            keys.forceActiveFocus();
        }
        Rectangle {
            z: -1
            anchors.fill: parent
            anchors.margins: -7
            radius: 8
            color: Qt.rgba(0.5, 0.5, 0.5, 0.12)
            border.width: 1.5
            border.color: Qt.alpha(Theme.accent, 0.9)
        }
    }

    // ---- the bars ----
    Item {
        id: dock
        readonly property int gap: 12
        readonly property int whole: bar.height + 8 + options.height
        readonly property real under: overlay.area.y + overlay.area.height
        readonly property bool below: under + gap + whole <= overlay.height - 8
        readonly property bool above: !below && overlay.area.y - gap - whole >= 8
        readonly property bool shown: overlay.chosen && overlay.mine && !overlay.bare && !overlay.picking && (overlay.action === "" || overlay.action === "shape")
        width: Math.min(overlay.width - 16, tools.implicitWidth + actions.implicitWidth + 14 + 25)
        height: whole
        x: Math.max(8, Math.min(overlay.width - width - 8, overlay.area.x + (overlay.area.width - width) / 2))
        y: below ? under + gap : above ? overlay.area.y - gap - height : Math.min(under, overlay.height) - gap - height
        visible: opacity > 0
        opacity: shown ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 130 * Theme.pace } }

        Glass {
            id: bar
            readonly property bool two: tools.implicitWidth + actions.implicitWidth + 39 > parent.width // rows, on narrow screens
            stage: picture; lit: overlay.lit; dim: config.dim
            radius: two ? 7 + Theme.px(17) : height / 2
            width: two ? Math.max(tools.implicitWidth, actions.implicitWidth) + 14 : parent.width
            height: two ? 20 + 2 * Theme.px(34) : 14 + Theme.px(34)
            x: (parent.width - width) / 2
            y: dock.below ? 0 : parent.height - height

            Row {
                id: tools
                x: bar.two ? (bar.width - width) / 2 : 7
                y: 7
                spacing: 2
                Repeater {
                    model: Tools.list
                    GlyphButton {
                        required property var modelData
                        implicitWidth: Theme.px(34)
                        glyph: modelData.kind === Tool.Box && config.filled && active ? "box" : modelData.glyph
                        label: modelData.name
                        key: modelData.key
                        tipAbove: !dock.below
                        active: overlay.tool === modelData.kind
                        onClicked: overlay.choose(modelData.kind)
                    }
                }
            }
            Rectangle {
                visible: !bar.two
                x: tools.x + tools.width + 12
                y: (parent.height - height) / 2
                width: 1
                height: Theme.px(20)
                color: Theme.line
            }
            Row {
                id: actions
                x: bar.two ? (bar.width - width) / 2 : bar.width - width - 7
                y: bar.two ? 13 + Theme.px(34) : 7
                spacing: 2
                component Act: GlyphButton { implicitWidth: Theme.px(34); tipAbove: !dock.below }
                Act { glyph: "undo"; label: qsTr("Undo"); key: "Ctrl+Z"; enabled: overlay.board.canUndo; onClicked: overlay.board.undo() }
                Act { glyph: "redo"; label: qsTr("Redo"); key: "Ctrl+Shift+Z"; enabled: overlay.board.canRedo; onClicked: overlay.board.redo() }
                Act { glyph: "pin"; label: qsTr("Pin to the screen"); key: "Ctrl+P"; onClicked: overlay.run("pin") }
                Act { glyph: "open-in-new"; label: qsTr("Open with…"); key: "Ctrl+O"; onClicked: overlay.run("openWith") }
                Act { glyph: "save-as"; label: qsTr("Save as…"); key: "Ctrl+Shift+S"; onClicked: overlay.run("saveAs") }
                Act { glyph: "save"; label: qsTr("Save"); key: "Ctrl+S"; onClicked: overlay.run("save") }
                Act { glyph: "close"; label: qsTr("Close"); key: "Esc"; danger: true; onClicked: overlay.run("quit") }
                Act { glyph: "content-copy"; label: qsTr("Copy"); key: "Ctrl+C"; primary: true; onClicked: overlay.run("copy") }
            }
        }

        Glass {
            id: options
            stage: picture; lit: overlay.lit; dim: config.dim
            visible: overlay.kind >= 0 && (overlay.kind !== Tool.Invert || overlay.board.selected >= 0)
            width: choices.width + 24
            height: Theme.px(44)
            x: Math.max(0, (parent.width - width) / 2)
            y: dock.below ? bar.height + 8 : bar.y - 8 - height
            Row {
                id: choices
                x: 12
                height: parent.height
                spacing: 10
                Row {
                    visible: Tools.colored(overlay.kind)
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 1
                    Repeater {
                        model: Tools.colors
                        Swatch {
                            required property string modelData
                            tint: modelData
                            chosen: overlay.kind >= 0 && Qt.colorEqual(tint, overlay.look("color") ?? "transparent")
                            onClicked: overlay.restyle({ color: tint })
                        }
                    }
                    GlyphButton {
                        id: more
                        implicitWidth: Theme.px(26)
                        glyph: "palette"
                        label: qsTr("Another color")
                        tipAbove: !dock.below
                        active: mixer.visible
                        onClicked: mixer.visible ? mixer.visible = false : mixer.show(overlay.look("color"))
                    }
                    GlyphButton {
                        implicitWidth: Theme.px(26)
                        glyph: "colorize"
                        label: qsTr("Color from the picture")
                        key: "G"
                        tipAbove: !dock.below
                        onClicked: overlay.picking = true
                    }
                }
                Rectangle { visible: Tools.colored(overlay.kind); anchors.verticalCenter: parent.verticalCenter; width: 1; height: Theme.px(18); color: Theme.line }
                Slide {
                    id: size
                    readonly property var range: Tools.sizes(overlay.kind)
                    visible: range !== null
                    anchors.verticalCenter: parent.verticalCenter
                    label: qsTr("Size")
                    from: range?.from ?? 0
                    to: range?.to ?? 1
                    curve: 1.6
                    value: overlay.kind >= 0 ? overlay.look("size") ?? 0 : 0
                    onMoved: value => overlay.restyle({ size: Math.round(value) })
                    onSettled: overlay.board.settle()
                }
                Text {
                    visible: size.visible
                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.px(22)
                    horizontalAlignment: Text.AlignRight
                    text: Math.round(size.value)
                    color: Theme.dim
                    font.pixelSize: Theme.px(12)
                    font.features: ({ "tnum": 1 })
                }
                GlyphButton {
                    visible: Tools.filled(overlay.kind)
                    anchors.verticalCenter: parent.verticalCenter
                    glyph: "fill"
                    label: qsTr("Fill")
                    key: "F"
                    tipAbove: !dock.below
                    active: overlay.kind >= 0 && !!overlay.look("filled")
                    onClicked: overlay.restyle({ filled: !overlay.look("filled") })
                }
                Row {
                    visible: overlay.kind === Tool.Text
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2
                    GlyphButton { glyph: "bold"; label: qsTr("Bold"); tipAbove: !dock.below; active: !!overlay.look("bold"); onClicked: overlay.restyle({ bold: !overlay.look("bold") }) }
                    GlyphButton { glyph: "italic"; label: qsTr("Italic"); tipAbove: !dock.below; active: !!overlay.look("italic"); onClicked: overlay.restyle({ italic: !overlay.look("italic") }) }
                }
                GlyphButton {
                    visible: overlay.board.selected >= 0
                    anchors.verticalCenter: parent.verticalCenter
                    glyph: "delete"
                    label: qsTr("Delete")
                    key: "Del"
                    danger: true
                    tipAbove: !dock.below
                    onClicked: overlay.board.remove()
                }
            }
        }
        ColorCard {
            id: mixer
            stage: picture; lit: overlay.lit; dim: config.dim
            visible: false
            x: Math.max(0, Math.min(parent.width - width, options.x + Theme.px(220) - width / 2))
            y: Math.max(8 - dock.y, dock.below && dock.y + dock.whole + 8 + height < overlay.height ? dock.whole + 8 : (dock.below ? 0 : options.y) - height - 8)
            onPicked: value => overlay.restyle({ color: value })
            onSettled: overlay.board.settle()
            onDone: { visible = false; keys.forceActiveFocus(); }
        }
        onShownChanged: if (!shown) mixer.visible = false
    }

    // ---- the colors around the mouse, with the right button ----
    Item {
        id: ring
        property int near: -1
        readonly property int reach: Theme.px(58)
        visible: false
        width: Theme.px(168)
        height: width
        scale: visible ? 1 : 0.8
        Behavior on scale { NumberAnimation { duration: 130 * Theme.pace; easing.type: Easing.OutBack } }
        function show(mx, my) {
            x = Math.max(4, Math.min(overlay.width - width - 4, mx - width / 2));
            y = Math.max(4, Math.min(overlay.height - height - 4, my - height / 2));
            near = -1;
            visible = true;
        }
        function aim(mx, my) {
            const dx = mx - x - width / 2, dy = my - y - height / 2, far = Math.hypot(dx, dy), count = Tools.colors.length;
            near = far > Theme.px(24) && far < Theme.px(110) ? (Math.round((Math.atan2(dy, dx) / (2 * Math.PI) + 0.25) * count) + count) % count : -1;
        }
        function pick(mx, my) {
            aim(mx, my);
            if (near >= 0)
                overlay.restyle({ color: Qt.color(Tools.colors[near]) });
            overlay.board.settle();
            visible = false;
        }
        Glass { anchors.fill: parent; stage: picture; lit: overlay.lit; dim: config.dim; enabled: false }
        Repeater {
            model: Tools.colors
            Swatch {
                required property string modelData
                required property int index
                readonly property real angle: (index / Tools.colors.length - 0.25) * 2 * Math.PI
                enabled: false
                implicitWidth: Theme.px(36)
                tint: modelData
                near: ring.near === index
                chosen: Qt.colorEqual(tint, config.color)
                x: ring.width / 2 + ring.reach * Math.cos(angle) - width / 2
                y: ring.height / 2 + ring.reach * Math.sin(angle) - height / 2
            }
        }
        Rectangle {
            anchors.centerIn: parent
            width: Theme.px(40)
            height: width
            radius: width / 2
            color: ring.near >= 0 ? Tools.colors[ring.near] : config.color
            border.width: 2
            border.color: Qt.rgba(1, 1, 1, 0.3)
        }
    }

    // ---- the pixels under the mouse ----
    Item {
        id: lens
        readonly property bool after: pointer.mouseX + 24 + width < overlay.width - 8
        readonly property bool under: pointer.mouseY + 24 + height < overlay.height - 8
        visible: pointer.containsMouse && overlay.mine && (overlay.picking || overlay.action === "choose" || overlay.area.width <= 0) && !overlay.bare
        x: after ? pointer.mouseX + 24 : pointer.mouseX - 24 - width
        y: under ? pointer.mouseY + 24 : pointer.mouseY - 24 - height
        width: loupe.width
        height: loupe.height + 8 + Theme.px(24)
        Loupe {
            id: loupe
            width: Theme.px(120)
            height: width
            board: overlay.board
            point: Qt.point(pointer.mouseX, pointer.mouseY)
        }
        Rectangle { anchors.fill: loupe; radius: width / 2; color: "transparent"; border.width: 2.5; border.color: overlay.picking ? overlay.board.colorAt(loupe.point) : Qt.rgba(1, 1, 1, 0.85) }
        Glass {
            stage: picture; lit: overlay.lit; dim: config.dim
            anchors.horizontalCenter: loupe.horizontalCenter
            y: loupe.height + 7
            width: spot.width + 20
            height: Theme.px(24)
            Row {
                id: spot
                anchors.centerIn: parent
                spacing: 6
                Rectangle { anchors.verticalCenter: parent.verticalCenter; width: Theme.px(10); height: width; radius: width / 2; color: overlay.board.colorAt(loupe.point); border.color: Theme.line }
                Text {
                    text: overlay.picking ? overlay.board.colorAt(loupe.point).toString() : Math.floor(pointer.mouseX * overlay.board.ratio) + ", " + Math.floor(pointer.mouseY * overlay.board.ratio)
                    color: Theme.text
                    font.pixelSize: Theme.px(11)
                    font.features: ({ "tnum": 1 })
                }
            }
        }
    }

    Glass { // the first times
        stage: picture; lit: overlay.lit; dim: config.dim
        visible: config.hint && overlay.mine && overlay.area.width <= 0 && overlay.action === ""
        width: Math.min(hints.implicitWidth + 36, overlay.width - 32)
        height: Math.max(Theme.px(42), hints.height + 20)
        radius: Theme.px(21)
        anchors.horizontalCenter: parent.horizontalCenter
        y: pointer.mouseY > overlay.height * 0.75 ? 60 : overlay.height - height - 72
        enabled: false
        Text {
            id: hints
            anchors.centerIn: parent
            width: Math.min(implicitWidth, parent.width - 24)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: overlay.board.windows.length ? qsTr("Drag to choose an area  ·  Click for the window  ·  Enter for the whole screen  ·  Esc to leave") : qsTr("Drag to choose an area  ·  Click or Enter for the whole screen  ·  Esc to leave")
            color: Theme.text
            font.pixelSize: Theme.px(13)
        }
    }
}
