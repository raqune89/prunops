import QtQuick
import QtQuick.Controls

ToolTip {
    id: tip
    delay: 450
    timeout: 7000
    padding: 6

    contentItem: Label {
        text: tip.text
        font.pixelSize: 10
        color: "#e8eef4"
        wrapMode: Text.Wrap
        width: Math.min(implicitWidth, 280)
        lineHeight: 1.25
    }

    background: Rectangle {
        color: "#15181c"
        border.width: 1
        border.color: theme.accent
        radius: 0
    }
}
