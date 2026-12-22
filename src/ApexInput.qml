import QtQuick
import QtQuick.Templates as T

T.TextField {
    id: field
    implicitHeight: 22
    font.pixelSize: 11
    color: "#ececec"
    placeholderTextColor: "#9c8f73"
    leftPadding: 6
    rightPadding: 6
    topPadding: 0
    bottomPadding: 1
    verticalAlignment: TextInput.AlignVCenter
    selectByMouse: true
    clip: true
    selectionColor: theme.accent
    selectedTextColor: theme.accentForeground

    // Inline APEX placeholder (never floats above the box like Material TextField)
    Text {
        x: field.leftPadding
        y: field.topPadding
        width: field.width - (field.leftPadding + field.rightPadding)
        height: field.height - (field.topPadding + field.bottomPadding)
        text: field.placeholderText
        font: field.font
        color: field.placeholderTextColor
        horizontalAlignment: field.horizontalAlignment
        verticalAlignment: Text.AlignVCenter
        visible: !field.length && !field.preeditText
        elide: Text.ElideRight
        renderType: field.renderType
    }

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
