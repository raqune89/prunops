import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: pop

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(520, (parent ? parent.width : 560) - 24)
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    Overlay.modal: Rectangle {
        color: "#aa0d0f12"
    }

    background: Rectangle {
        color: "#1b1d20"
        border.width: 1
        border.color: theme.accent
        radius: 0
    }

    contentItem: ColumnLayout {
        spacing: 0

        // APEX Header Bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 30
            color: theme.header

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 8
                spacing: 8

                Rectangle {
                    implicitWidth: 56; implicitHeight: 17
                    color: "#332a17"; border.width: 1; border.color: theme.accent
                    Label { anchors.centerIn: parent; text: "FEEDBACK"; font.pixelSize: 9; font.bold: true; color: theme.accent }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("REPORT A BUG OR SUGGEST A FEATURE")
                    font.pixelSize: 11; font.bold: true; color: "#eef2f6"
                    elide: Text.ElideRight
                }
                ApexButton {
                    compact: true; implicitWidth: 20
                    text: "×"
                    onClicked: pop.close()
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 14
            spacing: 10

            Label {
                Layout.fillWidth: true
                text: qsTr("Submit bugs or feature ideas directly through structured GitHub Issue forms. Your app version and OS are pre-filled automatically — zero FIO keys or company data are ever included.")
                font.pixelSize: 11; color: theme.foreground; wrapMode: Text.Wrap; lineHeight: 1.3
            }

            // Primary Action Cards
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                ApexButton {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    danger: true
                    text: qsTr("REPORT A BUG ↗")
                    onClicked: backend.openFeedbackUrl("bug")
                }

                ApexButton {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    primary: true
                    text: qsTr("SUGGEST A FEATURE ↗")
                    onClicked: backend.openFeedbackUrl("feature")
                }
            }

            // Sanitized Diagnostics Box
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("SANITIZED SYSTEM INFO (SAFE TO SHARE)")
                        font.pixelSize: 9; font.bold: true; color: theme.cyan
                    }
                    ApexButton {
                        compact: true
                        text: qsTr("COPY DIAGNOSTICS")
                        onClicked: backend.copyDiagnosticSummary()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: diagLbl.implicitHeight + 14
                    color: "#14161a"
                    border.width: 1; border.color: theme.border

                    Label {
                        id: diagLbl
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                        anchors.margins: 7
                        text: backend.diagnosticSummary()
                        font.pixelSize: 10
                        font.family: "monospace"
                        color: "#c8d2dc"
                        wrapMode: Text.Wrap
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                ApexButton {
                    text: qsTr("BROWSE & UPVOTE ISSUES ↗")
                    onClicked: backend.openFeedbackUrl("issues")
                }
                Item { Layout.fillWidth: true }
                ApexButton {
                    text: qsTr("CLOSE")
                    onClicked: pop.close()
                }
            }
        }
    }
}
