import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: tile
    property string cmd: ""
    property string title: ""
    property string metaText: ""
    property color metaColor: theme.muted
    default property alias content: body.data

    color: theme.surface
    border.width: 1
    border.color: theme.border
    radius: 0

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Exact APEX #26343e slate-blue buffer titlebar ("FLEET FLT", "INVENTORIES INV")
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 23
            color: theme.header

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 7
                anchors.rightMargin: 7
                spacing: 5

                Label {
                    text: tile.title.toUpperCase()
                    font.pixelSize: 10
                    font.bold: true
                    font.letterSpacing: 0.4
                    color: "#e2e8ed"
                    elide: Text.ElideRight
                }

                Label {
                    visible: tile.cmd.length > 0
                    text: tile.cmd
                    font.pixelSize: 9
                    color: "#7f96a6"
                }

                Item { Layout.fillWidth: true }

                Label {
                    visible: tile.metaText.length > 0
                    text: tile.metaText
                    font.pixelSize: 10
                    color: tile.metaColor
                    elide: Text.ElideRight
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: "#1b242b"
        }

        Item {
            id: body
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}
