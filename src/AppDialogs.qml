import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: dialogs
    property bool rightToLeft: false
    readonly property bool anyOpen: settingsDialog.opened || newPlanDialog.opened || helpPopup.opened

    function openSettings() { settingsDialog.open() }
    function openNewPlan(defaultPlanet) {
        newPlanPlanetField.text = defaultPlanet || backend.settingsMap.homePlanet || "ZV-896b"
        newPlanNameField.text = ""
        newPlanDialog.open()
    }
    function toggleHelp() {
        if (helpPopup.opened) helpPopup.close()
        else helpPopup.open()
    }
    function closeAll() {
        settingsDialog.close()
        newPlanDialog.close()
        helpPopup.close()
    }

    // Settings Dialog (FIO & Pricing)
    Dialog {
        id: settingsDialog
        objectName: "settingsDialog"
        anchors.centerIn: Overlay.overlay
        modal: true
        title: qsTr("SETTINGS")
        background: Rectangle {
            color: theme.surface
            border.color: theme.header
            border.width: 2
            radius: 0
        }
        standardButtons: Dialog.Save | Dialog.Cancel

        onOpened: {
            const s = backend.settingsMap
            userField.text = s.fioUsername || ""
            keyField.text = s.fioApiKey || ""
            codeField.text = s.companyCode || "OPTC"
            planetField.text = s.homePlanet || "ZV-896b"
            exBox.currentIndex = Math.max(0, exBox.model.indexOf(s.exchange || "AI1"))
            buyBox.currentIndex = Math.max(0, buyBox.model.indexOf(s.buyMode || "Ask"))
            sellBox.currentIndex = Math.max(0, sellBox.model.indexOf(s.sellMode || "Bid"))
            sfField.text = String(s.roundTripSf || 252)
            ffField.text = String(s.roundTripFf || 136)
            userField.forceActiveFocus()
        }
        onAccepted: {
            backend.saveSettings(
                userField.text, keyField.text, codeField.text, planetField.text,
                exBox.currentText, buyBox.currentText, sellBox.currentText,
                backend.settingsMap.shipWeightCap || 500,
                backend.settingsMap.shipVolumeCap || 500,
                parseFloat(sfField.text) || 252,
                parseFloat(ffField.text) || 136
            )
            backend.syncNow()
        }

        ColumnLayout {
            implicitWidth: 380
            spacing: 8
            LayoutMirroring.enabled: dialogs.rightToLeft
            LayoutMirroring.childrenInherit: true

            ApexInput { id: userField; Layout.fillWidth: true; placeholderText: qsTr("FIO Username") }
            ApexInput { id: keyField; Layout.fillWidth: true; placeholderText: qsTr("FIO Read-Only API Key"); echoMode: TextInput.Password }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                ApexInput { id: codeField; Layout.fillWidth: true; placeholderText: qsTr("Company Code") }
                ApexInput { id: planetField; Layout.fillWidth: true; placeholderText: qsTr("Home Planet ID") }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                ApexSelect { id: exBox; Layout.fillWidth: true; model: ["AI1", "CI1", "NC1", "IC1", "CI2", "NC2"] }
                ApexSelect { id: buyBox; Layout.fillWidth: true; model: ["Ask", "Bid", "Avg", "Mid"] }
                ApexSelect { id: sellBox; Layout.fillWidth: true; model: ["Bid", "Ask", "Avg", "Mid"] }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                ApexInput { id: sfField; Layout.fillWidth: true; placeholderText: qsTr("Round-trip SF") }
                ApexInput { id: ffField; Layout.fillWidth: true; placeholderText: qsTr("Round-trip FF") }
            }
        }
    }

    // New Base Plan Dialog
    Dialog {
        id: newPlanDialog
        objectName: "newPlanDialog"
        anchors.centerIn: Overlay.overlay
        modal: true
        title: qsTr("NEW BASE PLAN")
        background: Rectangle {
            color: theme.surface
            border.color: theme.header
            border.width: 2
            radius: 0
        }
        standardButtons: Dialog.Ok | Dialog.Cancel

        onOpened: newPlanNameField.forceActiveFocus()
        onAccepted: backend.createPlan(newPlanNameField.text, newPlanPlanetField.text)

        ColumnLayout {
            implicitWidth: 340
            spacing: 8
            LayoutMirroring.enabled: dialogs.rightToLeft
            LayoutMirroring.childrenInherit: true

            ApexInput {
                id: newPlanNameField
                Layout.fillWidth: true
                placeholderText: qsTr("Plan Name (e.g. Base 2 - Settlers)")
                onAccepted: newPlanDialog.accept()
            }
            ApexInput {
                id: newPlanPlanetField
                Layout.fillWidth: true
                placeholderText: qsTr("Planet Natural ID (e.g. ZV-896b)")
                onAccepted: newPlanDialog.accept()
            }
        }
    }

    // Keyboard Shortcuts Help Overlay (?)
    Popup {
        id: helpPopup
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        padding: 0
        background: Rectangle {
            color: theme.surface
            border.color: theme.border
            border.width: 1
            radius: 0
        }

        ColumnLayout {
            implicitWidth: 320
            spacing: 0
            LayoutMirroring.enabled: dialogs.rightToLeft
            LayoutMirroring.childrenInherit: true

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 24
                color: theme.header
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    text: qsTr("KEYBOARD SHORTCUTS")
                    font.pixelSize: 10
                    font.bold: true
                    color: "#e2e8ed"
                }
            }

            GridLayout {
                Layout.fillWidth: true
                Layout.margins: 12
                columns: 2
                columnSpacing: 16
                rowSpacing: 5

                Label { text: "1 – 5"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Switch APEX screens"); font.pixelSize: 11 }
                Label { text: "R"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Sync live FIO data"); font.pixelSize: 11 }
                Label { text: "/"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Focus search (Finder / Market)"); font.pixelSize: 11 }
                Label { text: "N"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("New base plan"); font.pixelSize: 11 }
                Label { text: ","; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Open settings"); font.pixelSize: 11 }
                Label { text: "?"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Show shortcuts"); font.pixelSize: 11 }
                Label { text: "Esc"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Close dialog"); font.pixelSize: 11 }
                Label { text: "Q"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Quit"); font.pixelSize: 11 }
            }
        }
    }
}
