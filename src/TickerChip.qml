import QtQuick
import QtQuick.Controls

Rectangle {
    id: chip
    property string ticker: ""
    property string category: ""
    property int chipWidth: 38
    property int chipHeight: 17

    implicitWidth: chipWidth
    implicitHeight: chipHeight
    radius: 0
    color: theme.tickerBg(ticker, category)
    border.width: 1
    border.color: theme.tickerBorder(ticker, category)

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 2
        color: theme.tickerBorder(chip.ticker, chip.category)
        opacity: 0.8
    }

    Label {
        anchors.centerIn: parent
        text: chip.ticker
        font.pixelSize: 10
        font.bold: true
        color: "#f0f0f0"
    }
}
