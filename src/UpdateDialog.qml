import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: pop

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(540, (parent ? parent.width : 580) - 24)
    modal: true
    focus: true
    padding: 0
    closePolicy: backend.updateState.downloading
                 ? Popup.NoAutoClose
                 : (Popup.CloseOnEscape | Popup.CloseOnPressOutside)

    readonly property var st: backend.updateState
    readonly property bool checking: Boolean(st.checking)
    readonly property bool available: Boolean(st.available)
    readonly property bool downloading: Boolean(st.downloading)
    readonly property bool canAutoInstall: Boolean(st.canAutoInstall)
    readonly property string errText: st.error || ""

    Overlay.modal: Rectangle {
        color: "#aa0d0f12"
    }

    background: Rectangle {
        color: "#1b1d20"
        border.width: 1
        border.color: pop.available ? theme.accent : theme.border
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
                    implicitWidth: 48; implicitHeight: 17
                    color: "#332a17"; border.width: 1; border.color: theme.accent
                    Label { anchors.centerIn: parent; text: "UPDATE"; font.pixelSize: 9; font.bold: true; color: theme.accent }
                }
                Label {
                    Layout.fillWidth: true
                    text: pop.available
                          ? qsTr("NEW VERSION AVAILABLE — v%1").arg(pop.st.version || "")
                          : qsTr("SOFTWARE UPDATES")
                    font.pixelSize: 11; font.bold: true; color: "#eef2f6"
                    elide: Text.ElideRight
                }
                ApexButton {
                    compact: true; implicitWidth: 20
                    enabled: !pop.downloading
                    text: "×"
                    onClicked: pop.close()
                }
            }
        }

        // Body
        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 14
            spacing: 10

            // Version Strip
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    text: qsTr("Installed: v%1").arg(pop.st.currentVersion || "")
                    font.pixelSize: 11; color: theme.muted
                }
                Label {
                    visible: pop.available
                    text: "→"
                    font.pixelSize: 11; color: theme.muted
                }
                Label {
                    visible: pop.available
                    text: qsTr("Latest: v%1").arg(pop.st.version || "")
                    font.pixelSize: 11; font.bold: true; color: theme.accent
                }
                Item { Layout.fillWidth: true }
                Label {
                    visible: pop.available && Number(pop.st.setupSizeMb || 0) > 0 && pop.canAutoInstall
                    text: qsTr("%1 MB · SHA-256 verified").arg(Number(pop.st.setupSizeMb || 0).toFixed(1))
                    font.pixelSize: 10; color: theme.cyan
                }
            }

            // Direct Clickable GitHub Release Link
            RowLayout {
                visible: pop.available
                Layout.fillWidth: true
                spacing: 6
                Label {
                    text: qsTr("GitHub Release:")
                    font.pixelSize: 10; color: theme.muted
                }
                Label {
                    Layout.fillWidth: true
                    text: (pop.st.releaseUrl || "https://github.com/raqune89/prunops/releases") + " ↗"
                    font.pixelSize: 10; font.underline: ghLinkMouse.containsMouse
                    color: ghLinkMouse.containsMouse ? theme.accent : theme.cyan
                    elide: Text.ElideMiddle
                    MouseArea {
                        id: ghLinkMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.openUpdateReleasePage()
                    }
                }
            }

            // Status / Error Banner
            Rectangle {
                visible: (pop.st.statusText || "").length > 0 || pop.errText.length > 0
                Layout.fillWidth: true
                implicitHeight: statusCol.implicitHeight + 14
                color: pop.errText.length > 0 ? "#361c1c" : "#15181c"
                border.width: 1
                border.color: pop.errText.length > 0 ? theme.red : (pop.available ? theme.border : theme.green)

                ColumnLayout {
                    id: statusCol
                    anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                    anchors.margins: 7
                    spacing: 6

                    Label {
                        Layout.fillWidth: true
                        text: pop.errText.length > 0 ? pop.errText : (pop.st.statusText || "")
                        font.pixelSize: 11
                        font.bold: pop.errText.length > 0 || !pop.available
                        color: pop.errText.length > 0 ? "#f0a8a6" : (pop.available ? "#e4eaf0" : theme.green)
                        wrapMode: Text.Wrap
                    }

                    // Download Progress Bar
                    Rectangle {
                        visible: pop.downloading
                        Layout.fillWidth: true
                        implicitHeight: 8
                        color: "#0f1114"
                        border.width: 1; border.color: theme.border
                        Rectangle {
                            anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                            width: Math.max(0, Math.min(1, Number(pop.st.progressPct || 0) / 100.0)) * (parent.width - 2)
                            color: theme.accent
                        }
                    }
                }
            }

            // Release Notes Box
            ColumnLayout {
                visible: pop.available && (pop.st.notes || "").length > 0
                Layout.fillWidth: true
                spacing: 4

                Label {
                    text: qsTr("WHAT'S NEW IN v%1").arg(pop.st.version || "")
                    font.pixelSize: 10; font.bold: true; color: theme.cyan
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 210
                    color: "#14161a"
                    border.width: 1; border.color: theme.border

                    Flickable {
                        anchors.fill: parent
                        anchors.margins: 8
                        clip: true
                        contentWidth: width
                        contentHeight: notesLbl.implicitHeight
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        Label {
                            id: notesLbl
                            width: parent.width
                            text: pop.st.notes || ""
                            font.pixelSize: 10
                            color: theme.foreground
                            wrapMode: Text.Wrap
                            lineHeight: 1.3
                        }
                    }
                }
            }

            // Data preservation reassurance
            Label {
                visible: pop.available
                Layout.fillWidth: true
                text: pop.canAutoInstall
                      ? qsTr("Your FIO credentials, plans, goals, and trips in %LOCALAPPDATA%\\prunops are always preserved. The downloaded installer is SHA-256 verified before launching.")
                      : qsTr("Your local data and plans are always preserved across upgrades. Click below to open the GitHub Release page.")
                font.pixelSize: 10; color: theme.muted; wrapMode: Text.Wrap
            }

            // Footer Actions
            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                ApexButton {
                    visible: pop.available && !pop.downloading
                    text: qsTr("SKIP VERSION")
                    onClicked: {
                        backend.skipAvailableUpdate()
                        pop.close()
                    }
                }

                ApexButton {
                    visible: pop.available && !pop.downloading
                    text: qsTr("RELEASE PAGE ↗")
                    onClicked: backend.openUpdateReleasePage()
                }

                Item { Layout.fillWidth: true }

                ApexButton {
                    visible: pop.downloading
                    danger: true
                    text: qsTr("CANCEL DOWNLOAD")
                    onClicked: backend.cancelUpdateDownload()
                }

                ApexButton {
                    visible: !pop.downloading
                    text: pop.available ? qsTr("LATER") : qsTr("CLOSE")
                    onClicked: pop.close()
                }

                ApexButton {
                    visible: !pop.available && !pop.checking && !pop.downloading
                    text: qsTr("CHECK AGAIN")
                    onClicked: backend.checkForUpdates(true)
                }

                ApexButton {
                    visible: pop.available && !pop.downloading
                    primary: true
                    text: pop.canAutoInstall ? qsTr("UPDATE NOW") : qsTr("OPEN DOWNLOAD ↗")
                    onClicked: backend.startUpdateInstall()
                }
            }
        }
    }
}
