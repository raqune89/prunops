import QtQuick
import QtQuick.Controls

// Authentic Prosperous Universe square commodity/building icon tile (~3.3x body
// text height, matching real APEX INV / PROD / CX proportions).
Rectangle {
    id: chip
    property string ticker: ""
    property string category: ""
    property int amount: 0
    property int tileSize: 36
    property bool clickable: true

    implicitWidth: tileSize
    implicitHeight: tileSize
    width: tileSize
    height: tileSize
    radius: 0
    border.width: 1
    border.color: (chip.clickable && chipMouse.containsMouse) ? theme.accent : theme.tickerBorder(ticker, category)

    gradient: Gradient {
        GradientStop { position: 0.0; color: Qt.lighter(theme.tickerBg(chip.ticker, chip.category), 1.32) }
        GradientStop { position: 1.0; color: Qt.darker(theme.tickerBg(chip.ticker, chip.category), 1.25) }
    }

    Label {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: chip.amount > 0 ? -4 : 0
        text: chip.ticker
        font.pixelSize: chip.tileSize >= 34 ? 11 : 10
        font.bold: true
        color: "#f4f6f8"
    }

    // Bottom-right quantity badge (exact APEX square tile overlay)
    Rectangle {
        visible: chip.amount > 0
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 1
        implicitWidth: Math.max(15, qtyLbl.implicitWidth + 5)
        implicitHeight: 12
        color: "#e615171b"

        Label {
            id: qtyLbl
            anchors.centerIn: parent
            text: String(chip.amount)
            font.pixelSize: 9
            font.bold: true
            color: "#ececec"
        }
    }

    MouseArea {
        id: chipMouse
        anchors.fill: parent
        enabled: chip.clickable && chip.ticker.length > 0
        hoverEnabled: true
        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: backend.requestInspect(
                       chip.category.toLowerCase() === "building" ? "BLD" : "MAT",
                       chip.ticker)
    }
}
