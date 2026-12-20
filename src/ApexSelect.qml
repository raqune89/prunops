import QtQuick
import QtQuick.Controls

ComboBox {
    id: box
    implicitHeight: 22
    font.pixelSize: 11

    background: Rectangle {
        color: box.activeFocus || box.popup.visible ? "#524322" : theme.inputBg
        border.width: 0
        radius: 0
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: theme.accent
            opacity: box.activeFocus || box.popup.visible ? 1.0 : 0.7
        }
    }

    contentItem: Label {
        leftPadding: 6
        rightPadding: box.indicator.width + 4
        text: box.displayText
        font.pixelSize: 11
        color: "#ececec"
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Label {
        x: box.width - width - 5
        y: (box.availableHeight - height) / 2
        text: "▾"
        font.pixelSize: 9
        color: theme.accent
    }

    // Compact APEX dropdown row delegate (overrides Material's huge 48px touch rows)
    delegate: ItemDelegate {
        id: del
        required property var modelData
        required property int index
        width: box.popup.width - 2
        height: 22
        padding: 0
        leftPadding: 6
        rightPadding: 6
        highlighted: box.highlightedIndex === index

        background: Rectangle {
            color: del.highlighted ? "#332a17" : (del.hovered ? "#2e3238" : theme.surface)
        }

        contentItem: Label {
            text: box.textRole ? (del.modelData[box.textRole] !== undefined ? del.modelData[box.textRole] : del.modelData) : del.modelData
            font.pixelSize: 11
            color: del.highlighted ? theme.accent : theme.foreground
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }

    popup: Popup {
        y: box.height
        width: Math.max(box.width, 76)
        implicitHeight: Math.min(240, contentItem.implicitHeight + 2)
        padding: 1
        background: Rectangle {
            color: theme.surface
            border.width: 1
            border.color: theme.accent
        }
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: box.popup.visible ? box.delegateModel : null
            currentIndex: box.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator {}
        }
    }
}
