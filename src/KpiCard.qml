import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: card
    property string title: ""
    property string value: ""
    property string subtitle: ""
    property color accentColor: theme.accent
    property string toolTip: ""

    implicitHeight: 50
    radius: 0
    color: theme.surface
    border.width: 1
    border.color: hoverHandler.hovered && toolTip.length > 0 ? theme.accent : theme.border

    HoverHandler {
        id: hoverHandler
    }

    ApexTip {
        visible: hoverHandler.hovered && card.toolTip.length > 0
        text: card.toolTip
    }

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 2
        color: card.accentColor
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 9
        anchors.rightMargin: 8
        anchors.topMargin: 5
        anchors.bottomMargin: 5
        spacing: 1

        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Label {
                text: card.title.toUpperCase()
                font.pixelSize: 9
                font.bold: true
                font.letterSpacing: 0.4
                color: theme.muted
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Label {
                visible: card.subtitle.length > 0
                text: card.subtitle
                font.pixelSize: 9
                color: theme.muted
                elide: Text.ElideRight
            }
        }
        Label {
            Layout.fillWidth: true
            text: card.value
            font.pixelSize: 15
            font.bold: true
            color: card.accentColor
            elide: Text.ElideRight
        }
    }
}
