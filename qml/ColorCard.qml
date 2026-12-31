// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Any color: its hue, how strong and how bright it is, or its code.
Glass {
    id: card
    property color value
    property real hue: 0
    property real strength: 1
    property real light: 1
    signal picked(color value)
    signal settled
    signal done
    width: Theme.px(224)
    height: code.y + code.height + 14
    radius: 18

    function show(color) {
        value = color;
        if (color.hsvHue >= 0)
            hue = color.hsvHue;
        strength = color.hsvSaturation;
        light = color.hsvValue;
        code.text = color.toString();
        visible = true;
    }
    function mix() {
        value = Qt.hsva(hue, strength, light, 1);
        code.text = value.toString();
        picked(value);
    }

    Rectangle {
        id: field
        x: 14
        y: 14
        width: parent.width - 28
        height: Theme.px(112)
        radius: 10
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#ffffff" }
            GradientStop { position: 1; color: Qt.hsva(card.hue, 1, 1, 1) }
        }
        Rectangle {
            anchors.fill: parent
            radius: 10
            gradient: Gradient {
                GradientStop { position: 0; color: "transparent" }
                GradientStop { position: 1; color: "#000000" }
            }
        }
        Rectangle {
            x: card.strength * parent.width - width / 2
            y: (1 - card.light) * parent.height - height / 2
            width: Theme.px(14)
            height: width
            radius: width / 2
            color: card.value
            border.width: 2
            border.color: "#ffffff"
        }
        MouseArea {
            anchors.fill: parent
            onPressed: mouse => set(mouse)
            onPositionChanged: mouse => set(mouse)
            onReleased: card.settled()
            function set(mouse) {
                card.strength = Math.max(0, Math.min(1, mouse.x / width));
                card.light = 1 - Math.max(0, Math.min(1, mouse.y / height));
                card.mix();
            }
        }
    }
    Rectangle {
        id: strip
        x: 14
        y: field.y + field.height + 12
        width: parent.width - 28
        height: Theme.px(14)
        radius: height / 2
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#ff0000" }
            GradientStop { position: 0.167; color: "#ffff00" }
            GradientStop { position: 0.333; color: "#00ff00" }
            GradientStop { position: 0.5; color: "#00ffff" }
            GradientStop { position: 0.667; color: "#0000ff" }
            GradientStop { position: 0.833; color: "#ff00ff" }
            GradientStop { position: 1; color: "#ff0000" }
        }
        Rectangle {
            x: card.hue * parent.width - width / 2
            y: (parent.height - height) / 2
            width: Theme.px(16)
            height: width
            radius: width / 2
            color: Qt.hsva(card.hue, 1, 1, 1)
            border.width: 2
            border.color: "#ffffff"
        }
        MouseArea {
            anchors.fill: parent
            anchors.margins: -4
            onPressed: mouse => set(mouse)
            onPositionChanged: mouse => set(mouse)
            onReleased: card.settled()
            function set(mouse) {
                card.hue = Math.max(0, Math.min(1, (mouse.x - 4) / strip.width));
                card.mix();
            }
        }
    }
    TextBox {
        id: code
        x: 14
        y: strip.y + strip.height + 12
        width: parent.width - 28
        height: Theme.px(34)
        label: qsTr("Code")
        onEdited: {
            const typed = text.startsWith("#") ? text : "#" + text;
            if (/^#[0-9a-fA-F]{6}$/.test(typed)) {
                const color = Qt.color(typed);
                card.value = color;
                if (color.hsvHue >= 0)
                    card.hue = color.hsvHue;
                card.strength = color.hsvSaturation;
                card.light = color.hsvValue;
                card.picked(color);
            }
        }
        onAccepted: card.done()
        input.Keys.onEscapePressed: card.done()
    }
}
