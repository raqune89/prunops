import QtQuick
import QtQuick.Controls

// Authentic Prosperous Universe square commodity/building icon tile with
// category gradient tint and optional bottom-right quantity badge.
Rectangle {
    id: chip
    property string ticker: ""
    property string category: ""
    property int amount: 0
    property int tileSize: 28

    implicitWidth: tileSize
    implicitHeight: tileSize
    width: tileSize
    height: tileSize
    radius: 0
    border.width: 1
    border.color: theme.tickerBorder(ticker, category)

    gradient: Gradient {
        GradientStop { position: 0.0; color: Qt.lighter(theme.tickerBg(chip.ticker, chip.category), 1.25) }
        GradientStop { position: 1.0; color: Qt.darker(theme.tickerBg(chip.ticker, chip.category), 1.2) }
    }

    Label {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: chip.amount > 0 ? -3 : 0
        text: chip.ticker
        font.pixelSize: chip.tileSize >= 28 ? 9 : 8
        font.bold: true
        color: "#f2f4f6"
    }

    // Bottom-right quantity pill (just like APEX inventory & recipe tiles)
    Rectangle {
        visible: chip.amount > 0
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 1
        implicitWidth: Math.max(12, qtyLbl.implicitWidth + 4)
        implicitHeight: 10
        color: "#d916181c"

        Label {
            id: qtyLbl
            anchors.centerIn: parent
            text: String(chip.amount)
            font.pixelSize: 8
            font.bold: true
            color: "#e6e6e6"
        }
    }
}
