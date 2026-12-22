import QtQuick
import QtQuick.Controls

AbstractButton {
    id: btn
    property bool primary: false
    property bool danger: false
    property bool compact: false
    property string toolTip: ""

    implicitWidth: Math.max(compact ? 20 : 48, lbl.implicitWidth + (compact ? 8 : 14))
    implicitHeight: compact ? 19 : 21

    ApexTip {
        visible: btn.hovered && btn.toolTip.length > 0
        text: btn.toolTip
    }

    background: Rectangle {
        radius: 0
        border.width: 1
        color: {
            if (!btn.enabled) return "#242424"
            if (btn.primary) return btn.down ? "#cc8800" : (btn.hovered ? "#ffba26" : theme.accent)
            if (btn.danger) return btn.down ? "#662424" : (btn.hovered ? "#542121" : "#361c1c")
            return btn.down ? "#3b3e42" : (btn.hovered ? "#34373b" : "#2c2e32")
        }
        border.color: {
            if (!btn.enabled) return "#2d2d2d"
            if (btn.primary) return theme.accent
            if (btn.danger) return "#7a3030"
            return btn.hovered ? theme.accent : "#3c4046"
        }
    }

    contentItem: Label {
        id: lbl
        text: btn.text
        font.pixelSize: 10
        font.bold: btn.primary || btn.compact
        font.letterSpacing: btn.primary ? 0.4 : 0.2
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: {
            if (!btn.enabled) return "#555555"
            if (btn.primary) return theme.accentForeground
            if (btn.danger) return "#e8a5a3"
            return "#c4cbd1"
        }
    }
}
