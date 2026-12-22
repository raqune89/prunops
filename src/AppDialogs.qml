import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: dialogs
    property bool rightToLeft: false
    readonly property bool anyOpen: newPlanDialog.opened || editGoalDialog.opened || advisorPopup.opened || aboutDialog.opened
    signal requestLaunchTour()
    signal requestOpenSettings()

    property int editingGoalIndex: -1

    function openSettings() { requestOpenSettings() }
    function openAbout() { aboutDialog.open() }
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
    function closeAll() {
        newPlanDialog.close()
        editGoalDialog.close()
        advisorPopup.close()
        aboutDialog.close()
    }

    // About Dialog
    Dialog {
        id: aboutDialog
        objectName: "aboutDialog"
        anchors.centerIn: Overlay.overlay
        modal: true
        Overlay.modal: Rectangle { color: "#aa0d0f12" }
        title: qsTr("ABOUT PRUN OPS")
        background: Rectangle {
            color: theme.surface
            border.color: theme.header
            border.width: 2
            radius: 0
        }
        standardButtons: Dialog.Close

        ColumnLayout {
            implicitWidth: 420
            spacing: 8
            LayoutMirroring.enabled: dialogs.rightToLeft
            LayoutMirroring.childrenInherit: true

            Label {
                text: qsTr("PrUn Ops — Prosperous Universe Operations & Base Planner")
                font.pixelSize: 12; font.bold: true; color: theme.accent
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("Standalone cross-platform C++17 / Qt 6 Quick desktop companion styled after the native APEX interface. All company data is fetched read-only from the community FIO API (rest.fnar.net) and stored strictly on your local computer.")
                font.pixelSize: 11; color: theme.foreground; wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("Local Data Folder: %1").arg(backend.dataDir)
                font.pixelSize: 10; color: theme.cyan; wrapMode: Text.WrapAnywhere
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                ApexButton {
                    compact: true
                    text: qsTr("OPEN DATA FOLDER")
                    onClicked: backend.openDataDirectory()
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: "github.com/raqune89/prunops"
                    font.pixelSize: 10; color: theme.muted
                }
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
}
