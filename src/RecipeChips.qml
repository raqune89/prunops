import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Renders a Prosperous Universe recipe as authentic 36x36 square APEX item tiles:
//   [H2O 4] -> [GRN 4]   or   [BEA 1][GRN 1][VEG 1] -> [RAT 10]
RowLayout {
    id: root
    property var inputs: []   // [{ ticker, amount }]
    property var outputs: []  // [{ ticker, amount }]
    property int tileSize: 36

    spacing: 4

    Repeater {
        model: root.inputs || []
        delegate: TickerChip {
            required property var modelData
            ticker: modelData.ticker || ""
            amount: Math.round(Number(modelData.amount || 0))
            tileSize: root.tileSize
        }
    }

    Label {
        visible: (root.inputs || []).length > 0 && (root.outputs || []).length > 0
        text: "→"
        font.pixelSize: 13
        font.bold: true
        color: theme.muted
        Layout.leftMargin: 3
        Layout.rightMargin: 3
    }

    Repeater {
        model: root.outputs || []
        delegate: TickerChip {
            required property var modelData
            ticker: modelData.ticker || ""
            amount: Math.round(Number(modelData.amount || 0))
            tileSize: root.tileSize
        }
    }
}
