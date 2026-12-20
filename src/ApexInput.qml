import QtQuick
import QtQuick.Controls

TextField {
    id: field
    implicitHeight: 22
    font.pixelSize: 11
    color: "#ececec"
    placeholderTextColor: "#9c8f73"
    leftPadding: 6
    rightPadding: 6
    topPadding: 2
    bottomPadding: 2
    selectionColor: theme.accent
    selectedTextColor: theme.accentForeground

    // Authentic APEX warm amber-tinted input bar with crisp bottom amber rule
    background: Rectangle {
        color: field.activeFocus ? "#524322" : theme.inputBg
        border.width: 0
        radius: 0

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: field.activeFocus ? 2 : 1
            color: theme.accent
            opacity: field.activeFocus ? 1.0 : 0.7
        }
    }
}
