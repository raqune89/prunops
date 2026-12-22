import QtQuick
import QtQuick.Controls

Item {
    id: root
    property string text: ""
    property string sortKey: ""
    property string currentKey: ""
    property bool ascending: true
    property bool defaultAsc: false
    property int horizontalAlignment: Text.AlignLeft
    property string toolTip: ""
    signal toggled(string key, bool asc)

    readonly property bool active: sortKey.length > 0 && currentKey === sortKey
    readonly property bool sortable: sortKey.length > 0
    implicitHeight: 20
    implicitWidth: lbl.implicitWidth

    Label {
        id: lbl
        anchors.fill: parent
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: root.horizontalAlignment
        text: root.active ? (root.text + (root.ascending ? " ▲" : " ▼")) : root.text
        font.pixelSize: 10
        font.bold: root.active
        color: root.active ? theme.accent : (ma.containsMouse ? "#d5dde5" : theme.muted)
        elide: Text.ElideRight
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.sortable ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: {
            if (!root.sortable)
                return
            if (root.active)
                root.toggled(root.sortKey, !root.ascending)
            else
                root.toggled(root.sortKey, root.defaultAsc)
        }
    }

    ApexTip {
        visible: ma.containsMouse && root.toolTip.length > 0
        text: root.toolTip
    }
}
