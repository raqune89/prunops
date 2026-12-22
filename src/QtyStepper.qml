import QtQuick
import QtQuick.Layouts

RowLayout {
    id: stepper

    property int value: 10
    property int minValue: 0
    property int maxValue: 999999
    property bool liveRow: false
    property bool tight: false
    property int inputWidth: tight ? 44 : 56
    property string placeholderText: qsTr("Qty")

    signal valueEdited(int newValue)
    signal accepted(int currentValue)
    signal deltaClicked(int delta)
    signal customCommitted(int newValue)

    spacing: 2

    function setDisplayValue(v) {
        const clamped = Math.max(minValue, Math.min(maxValue, Math.round(v)))
        value = clamped
        qtyField.text = String(clamped)
    }

    function focusInput() {
        qtyField.forceActiveFocus()
        qtyField.selectAll()
    }

    function applyStep(d) {
        if (liveRow) {
            deltaClicked(d)
            return
        }
        const parsed = parseInt(qtyField.text, 10)
        const base = isNaN(parsed) ? value : parsed
        const next = Math.max(minValue, Math.min(maxValue, base + d))
        value = next
        qtyField.text = String(next)
        valueEdited(next)
    }

    function commitField(triggerAccepted) {
        const raw = qtyField.text.trim()
        const parsed = parseInt(raw, 10)
        if (liveRow) {
            if (!isNaN(parsed) && parsed !== value) {
                customCommitted(Math.max(0, Math.min(maxValue, parsed)))
            } else {
                qtyField.text = String(value)
            }
            return
        }
        const next = isNaN(parsed) ? minValue : Math.max(minValue, Math.min(maxValue, parsed))
        value = next
        qtyField.text = String(next)
        valueEdited(next)
        if (triggerAccepted)
            accepted(next)
    }

    onValueChanged: {
        if (!qtyField.activeFocus)
            qtyField.text = String(value)
    }

    ApexButton {
        compact: true
        implicitWidth: stepper.tight ? 28 : 34
        text: "-100"
        onClicked: stepper.applyStep(-100)
    }
    ApexButton {
        compact: true
        implicitWidth: stepper.tight ? 24 : 28
        text: "-10"
        onClicked: stepper.applyStep(-10)
    }
    ApexButton {
        compact: true
        implicitWidth: stepper.tight ? 20 : 24
        text: "-1"
        onClicked: stepper.applyStep(-1)
    }

    ApexInput {
        id: qtyField
        Layout.preferredWidth: stepper.inputWidth
        implicitHeight: stepper.tight ? 19 : 22
        horizontalAlignment: TextInput.AlignHCenter
        font.bold: true
        font.pixelSize: stepper.tight ? 10 : 11
        placeholderText: stepper.placeholderText
        text: String(stepper.value)
        inputMethodHints: Qt.ImhFormattedNumbersOnly
        onTextEdited: {
            if (stepper.liveRow)
                return
            const raw = text.trim()
            if (raw === "" || raw === "-")
                return
            const parsed = parseInt(raw, 10)
            if (!isNaN(parsed)) {
                const clamped = Math.max(stepper.minValue, Math.min(stepper.maxValue, parsed))
                stepper.value = clamped
                stepper.valueEdited(clamped)
            }
        }
        onAccepted: stepper.commitField(true)
        onEditingFinished: stepper.commitField(false)
    }

    ApexButton {
        compact: true
        implicitWidth: stepper.tight ? 20 : 24
        text: "+1"
        onClicked: stepper.applyStep(1)
    }
    ApexButton {
        compact: true
        implicitWidth: stepper.tight ? 24 : 28
        text: "+10"
        onClicked: stepper.applyStep(10)
    }
    ApexButton {
        compact: true
        implicitWidth: stepper.tight ? 28 : 34
        text: "+100"
        onClicked: stepper.applyStep(100)
    }
}
