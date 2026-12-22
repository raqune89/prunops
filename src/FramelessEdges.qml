import QtQuick

// Invisible edge/corner resize strips + crisp 1px APEX outer border for frameless floating windows.
Item {
    id: frame
    required property Window targetWindow
    property int edgeSize: 6
    property color borderColor: theme.accent
    anchors.fill: parent
    z: 900

    // Crisp outer APEX window border (non-blocking)
    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.width: 1
        border.color: frame.borderColor
        radius: 0
    }

    // Top edge
    MouseArea {
        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
        anchors.leftMargin: frame.edgeSize; anchors.rightMargin: frame.edgeSize
        height: frame.edgeSize
        cursorShape: Qt.SizeVerCursor
        onPressed: frame.targetWindow.startSystemResize(Qt.TopEdge)
    }
    // Bottom edge
    MouseArea {
        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
        anchors.leftMargin: frame.edgeSize; anchors.rightMargin: frame.edgeSize
        height: frame.edgeSize
        cursorShape: Qt.SizeVerCursor
        onPressed: frame.targetWindow.startSystemResize(Qt.BottomEdge)
    }
    // Left edge
    MouseArea {
        anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.left: parent.left
        anchors.topMargin: frame.edgeSize; anchors.bottomMargin: frame.edgeSize
        width: frame.edgeSize
        cursorShape: Qt.SizeHorCursor
        onPressed: frame.targetWindow.startSystemResize(Qt.LeftEdge)
    }
    // Right edge
    MouseArea {
        anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.right: parent.right
        anchors.topMargin: frame.edgeSize; anchors.bottomMargin: frame.edgeSize
        width: frame.edgeSize
        cursorShape: Qt.SizeHorCursor
        onPressed: frame.targetWindow.startSystemResize(Qt.RightEdge)
    }

    // Corners
    MouseArea {
        anchors.left: parent.left; anchors.top: parent.top
        width: frame.edgeSize * 2; height: frame.edgeSize * 2
        cursorShape: Qt.SizeFDiagCursor
        onPressed: frame.targetWindow.startSystemResize(Qt.TopEdge | Qt.LeftEdge)
    }
    MouseArea {
        anchors.right: parent.right; anchors.top: parent.top
        width: frame.edgeSize * 2; height: frame.edgeSize * 2
        cursorShape: Qt.SizeBDiagCursor
        onPressed: frame.targetWindow.startSystemResize(Qt.TopEdge | Qt.RightEdge)
    }
    MouseArea {
        anchors.left: parent.left; anchors.bottom: parent.bottom
        width: frame.edgeSize * 2; height: frame.edgeSize * 2
        cursorShape: Qt.SizeBDiagCursor
        onPressed: frame.targetWindow.startSystemResize(Qt.BottomEdge | Qt.LeftEdge)
    }
    MouseArea {
        anchors.right: parent.right; anchors.bottom: parent.bottom
        width: frame.edgeSize * 2; height: frame.edgeSize * 2
        cursorShape: Qt.SizeFDiagCursor
        onPressed: frame.targetWindow.startSystemResize(Qt.BottomEdge | Qt.RightEdge)
    }
}
