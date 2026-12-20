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
        rightPadding: box.indicator.width + 6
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
        font.pixelSize: 10
        color: theme.accent
    }

    popup: Popup {
        y: box.height
        width: box.width
        implicitHeight: Math.min(260, contentItem.implicitHeight + 2)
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
