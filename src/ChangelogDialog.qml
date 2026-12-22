import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: pop

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(600, (parent ? parent.width : 640) - 24)
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    property bool showFullHistory: false
    property string headerTitle: qsTr("RELEASE NOTES & CHANGELOG")
    property string subTitle: ""
    property string bodyText: ""
    property string githubUrl: "https://github.com/raqune89/prunops/releases"

    function openPostUpdate() {
        const info = backend.postUpdateChangelog || {}
        showFullHistory = false
        headerTitle = qsTr("UPDATED TO PRUN OPS v%1 — WHAT'S NEW").arg(info.currentVersion || "")
        subTitle = info.previousVersion
                   ? qsTr("Upgraded from v%1 → v%2 · All local plans, goals, and FIO settings preserved.")
                     .arg(info.previousVersion).arg(info.currentVersion || "")
                   : qsTr("Welcome to PrUn Ops v%1").arg(info.currentVersion || "")
        bodyText = info.notes || backend.fullChangelogText()
        githubUrl = info.releaseUrl || "https://github.com/raqune89/prunops/releases"
        open()
    }

    function openFullChangelog() {
        showFullHistory = true
        headerTitle = qsTr("PRUN OPS — FULL CHANGELOG")
        subTitle = qsTr("Complete version history bundled with this release.")
        bodyText = backend.fullChangelogText()
        githubUrl = "https://github.com/raqune89/prunops/releases"
        open()
    }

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
                    implicitWidth: 42; implicitHeight: 17
                    color: "#103242"; border.width: 1; border.color: theme.cyan
                    Label { anchors.centerIn: parent; text: "NOTES"; font.pixelSize: 9; font.bold: true; color: theme.cyan }
                }
                Label {
                    Layout.fillWidth: true
                    text: pop.headerTitle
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
                visible: pop.subTitle.length > 0
                Layout.fillWidth: true
                text: pop.subTitle
                font.pixelSize: 11; font.bold: true; color: theme.green
                wrapMode: Text.Wrap
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 340
                color: "#14161a"
                border.width: 1; border.color: theme.border

                Flickable {
                    anchors.fill: parent
                    anchors.margins: 10
                    clip: true
                    contentWidth: width
                    contentHeight: clLbl.implicitHeight
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    Label {
                        id: clLbl
                        width: parent.width
                        text: pop.bodyText
                        font.pixelSize: 11
                        color: theme.foreground
                        wrapMode: Text.Wrap
                        lineHeight: 1.35
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                ApexButton {
                    text: qsTr("VIEW ON GITHUB ↗")
                    onClicked: Qt.openUrlExternally(pop.githubUrl)
                }
                ApexButton {
                    visible: !pop.showFullHistory
                    text: qsTr("FULL HISTORY")
                    onClicked: pop.openFullChangelog()
                }
                Item { Layout.fillWidth: true }
                ApexButton {
                    primary: true
                    text: qsTr("GOT IT")
                    onClicked: pop.close()
                }
            }
        }
    }
}
