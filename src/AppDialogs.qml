import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: dialogs
    property bool rightToLeft: false
    readonly property bool anyOpen: settingsDialog.opened || newPlanDialog.opened || editGoalDialog.opened || advisorPopup.opened || helpPopup.opened
    signal requestLaunchTour()

    property int editingGoalIndex: -1

    function openSettings() { settingsDialog.open() }
    function openNewPlan(defaultPlanet) {
        newPlanPlanetField.text = defaultPlanet || backend.settingsMap.homePlanet || ""
        newPlanNameField.text = ""
        newPlanDialog.open()
    }
    function openEditGoal(g) {
        editingGoalIndex = g.index
        egPhase.text = g.phase || "Phase 1"
        egTitle.text = g.title || ""
        egType.currentIndex = Math.max(0, egType.model.indexOf(g.type || "Milestone"))
        egTarget.text = String(g.target || 0)
        egCurrent.text = String(g.manualCurrent !== undefined ? g.manualCurrent : (g.current || 0))
        egAuto.checked = Boolean(g.autoLink)
        egStatus.currentIndex = Math.max(0, egStatus.model.indexOf(g.status || "Not Started"))
        egNotes.text = g.notes || ""
        editGoalDialog.open()
    }
    function openAdvisor() { advisorPopup.open() }
    function toggleHelp() {
        if (helpPopup.opened) helpPopup.close()
        else helpPopup.open()
    }
    function closeAll() {
        settingsDialog.close()
        newPlanDialog.close()
        editGoalDialog.close()
        advisorPopup.close()
        helpPopup.close()
    }

    // Settings Dialog (FIO & Pricing)
    Dialog {
        id: settingsDialog
        objectName: "settingsDialog"
        anchors.centerIn: Overlay.overlay
        modal: true
        Overlay.modal: Rectangle { color: "#aa0d0f12" }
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
            codeField.text = s.companyCode || ""
            planetField.text = s.homePlanet || ""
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
        Overlay.modal: Rectangle { color: "#aa0d0f12" }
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
                placeholderText: qsTr("Planet Natural ID (e.g. OT-580b)")
                onAccepted: newPlanDialog.accept()
            }
        }
    }

    // Edit Goal Dialog
    Dialog {
        id: editGoalDialog
        objectName: "editGoalDialog"
        anchors.centerIn: Overlay.overlay
        modal: true
        Overlay.modal: Rectangle { color: "#aa0d0f12" }
        title: qsTr("EDIT GOAL")
        background: Rectangle {
            color: theme.surface
            border.color: theme.header
            border.width: 2
            radius: 0
        }
        standardButtons: Dialog.Save | Dialog.Cancel

        onOpened: egTitle.forceActiveFocus()
        onAccepted: {
            backend.updateGoal(
                dialogs.editingGoalIndex,
                egPhase.text,
                egTitle.text,
                egType.currentText,
                parseFloat(egTarget.text) || 0,
                parseFloat(egCurrent.text) || 0,
                egAuto.checked,
                egStatus.currentText,
                egNotes.text
            )
        }

        ColumnLayout {
            implicitWidth: 380
            spacing: 8
            LayoutMirroring.enabled: dialogs.rightToLeft
            LayoutMirroring.childrenInherit: true

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                ApexInput { id: egPhase; Layout.preferredWidth: 96; placeholderText: qsTr("Phase") }
                ApexSelect { id: egType; Layout.preferredWidth: 100; model: ["AIC", "AIC/d", "Area", "Bases", "Expert", "Milestone"] }
                ApexSelect { id: egStatus; Layout.fillWidth: true; model: ["Not Started", "In Progress", "Done"] }
            }
            ApexInput { id: egTitle; Layout.fillWidth: true; placeholderText: qsTr("Milestone title") }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                ApexInput { id: egCurrent; Layout.fillWidth: true; placeholderText: qsTr("Current"); enabled: !egAuto.checked; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                ApexInput { id: egTarget; Layout.fillWidth: true; placeholderText: qsTr("Target"); inputMethodHints: Qt.ImhFormattedNumbersOnly }
            }
            CheckBox {
                id: egAuto
                implicitHeight: 22
                text: qsTr("Auto-link current value from live FIO (AIC / AIC/d / Area)")
                font.pixelSize: 10
            }
            ApexInput { id: egNotes; Layout.fillWidth: true; placeholderText: qsTr("Notes") }
        }
    }

    // Smart Goal Advisor Popup
    Popup {
        id: advisorPopup
        objectName: "advisorPopup"
        anchors.centerIn: Overlay.overlay
        width: 680
        height: 440
        modal: true
        focus: true
        Overlay.modal: Rectangle { color: "#aa0d0f12" }
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        padding: 0
        background: Rectangle {
            color: theme.surface
            border.color: theme.accent
            border.width: 1
            radius: 0
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0
            LayoutMirroring.enabled: dialogs.rightToLeft
            LayoutMirroring.childrenInherit: true

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 26
                color: theme.header
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 8
                    Label { text: qsTr("GAME-STATE GOAL ADVISOR"); font.pixelSize: 10; font.bold: true; color: "#e2e8ed" }
                    Label { text: "ADV"; font.pixelSize: 9; color: "#7f96a6" }
                    Item { Layout.fillWidth: true }
                    ApexButton {
                        primary: true
                        enabled: backend.suggestedGoals.length > 0
                        text: qsTr("+ ADD ALL (%1)").arg(backend.suggestedGoals.length)
                        onClicked: backend.acceptAllSuggestedGoals()
                    }
                    ApexButton { compact: true; text: "×"; onClicked: advisorPopup.close() }
                }
            }

            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: 8
                clip: true
                spacing: 4
                model: backend.suggestedGoals
                delegate: Rectangle {
                    required property var modelData
                    width: ListView.view.width
                    implicitHeight: advRow.implicitHeight + 10
                    color: theme.rowAlt
                    border.width: 1
                    border.color: theme.divider

                    RowLayout {
                        id: advRow
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 8

                        Rectangle {
                            Layout.preferredWidth: 58
                            implicitHeight: 18
                            color: modelData.severity === "URGENT" ? "#4d1d1d"
                                 : (modelData.severity === "PROFIT" ? "#1e3d24" : "#223447")
                            border.width: 1
                            border.color: modelData.severity === "URGENT" ? theme.red
                                        : (modelData.severity === "PROFIT" ? theme.green : theme.cyan)
                            Label {
                                anchors.centerIn: parent
                                text: modelData.severity
                                font.pixelSize: 9; font.bold: true
                                color: modelData.severity === "URGENT" ? theme.red
                                     : (modelData.severity === "PROFIT" ? theme.green : theme.cyan)
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: modelData.title
                                font.pixelSize: 11; font.bold: true
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.rationale
                                font.pixelSize: 10
                                color: theme.muted
                                wrapMode: Text.Wrap
                            }
                        }

                        ApexButton {
                            primary: true
                            text: qsTr("+ ADD")
                            onClicked: backend.acceptSuggestedGoal(modelData.index)
                        }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.margins: 16
                visible: backend.suggestedGoals.length === 0
                text: qsTr("All suggested goals are already in your roadmap or no urgent actions detected.")
                color: theme.muted
                font.pixelSize: 11
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    // Keyboard Shortcuts Help Overlay (?)
    Popup {
        id: helpPopup
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        width: 340
        height: 266
        modal: true
        focus: true
        Overlay.modal: Rectangle { color: "#aa0d0f12" }
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        padding: 0
        background: Rectangle {
            color: theme.surface
            border.color: theme.accent
            border.width: 1
            radius: 0
        }

        ColumnLayout {
            anchors.fill: parent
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

                Label { text: "1 – 6"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Switch APEX screens"); font.pixelSize: 11 }
                Label { text: "R"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Sync live FIO data"); font.pixelSize: 11 }
                Label { text: "/"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                Label { text: qsTr("Focus search (Finder / Market / Trip)"); font.pixelSize: 11 }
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

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                Layout.bottomMargin: 10
                ApexButton {
                    Layout.fillWidth: true
                    primary: true
                    text: qsTr("LAUNCH GUIDED WALKTHROUGH")
                    onClicked: {
                        helpPopup.close()
                        dialogs.requestLaunchTour()
                    }
                }
            }
        }
    }
}
