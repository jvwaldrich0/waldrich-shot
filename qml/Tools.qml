// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick
import WaldrichShot

// What can be drawn, with the keys of Flameshot.
QtObject {
    readonly property var list: [
        { kind: Tool.Pencil, glyph: "pencil", key: "P", name: qsTr("Pencil") },
        { kind: Tool.Line, glyph: "line", key: "D", name: qsTr("Line") },
        { kind: Tool.Arrow, glyph: "arrow", key: "A", name: qsTr("Arrow") },
        { kind: Tool.Box, glyph: "box", key: "S", name: qsTr("Rectangle") },
        { kind: Tool.Oval, glyph: "oval", key: "C", name: qsTr("Ellipse") },
        { kind: Tool.Marker, glyph: "marker", key: "M", name: qsTr("Marker") },
        { kind: Tool.Text, glyph: "text", key: "T", name: qsTr("Text") },
        { kind: Tool.Counter, glyph: "counter", key: "N", name: qsTr("Numbers") },
        { kind: Tool.Pixelate, glyph: "pixelate", key: "B", name: qsTr("Pixelate") },
        { kind: Tool.Invert, glyph: "invert", key: "I", name: qsTr("Invert colors") }]
    readonly property var colors: ["#ff3b30", "#ff9500", "#ffcc00", "#34c759", "#00c7be", "#0a84ff", "#af52de", "#ffffff", "#1c1c1f"]

    // where its size is kept, and between which values
    function sizes(kind) {
        switch (kind) {
        case Tool.Marker: return { key: "markerSize", from: 6, to: 80 };
        case Tool.Text: return { key: "textSize", from: 10, to: 120 };
        case Tool.Counter: return { key: "counterSize", from: 9, to: 60 };
        case Tool.Pixelate: return { key: "pixelSize", from: 4, to: 40 };
        case Tool.Invert: return null;
        default: return { key: "strokeSize", from: 1, to: 40 };
        }
    }
    function colored(kind) { return kind !== Tool.Pixelate && kind !== Tool.Invert; }
    function filled(kind) { return kind === Tool.Box || kind === Tool.Oval; }
}
