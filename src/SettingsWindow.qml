import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Resizable standalone APEX Settings window (FIO API, Exchange, Fleet Defaults, UI Zoom & Local Data).
Window {
    id: settingsWin
    objectName: "settingsWindow"
    width: 640
    height: 620
    minimumWidth: 500
    minimumHeight: 460
    visible: false
    flags: Qt.Window | Qt.FramelessWindowHint
    title: qsTr("PRUN OPS // SETTINGS")
    color: theme.background

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    property bool rightToLeft: false
    property bool showApiKey: false
    readonly property bool opened: visible

    function open() {
        const s = backend.settingsMap
        userField.text = s.fioUsername || ""
        keyField.text = s.fioApiKey || ""
        codeField.text = s.companyCode || backend.companyCode || ""
        planetField.text = s.homePlanet || ""
        exBox.currentIndex = Math.max(0, exBox.model.indexOf(s.exchange || "AI1"))
        buyBox.currentIndex = Math.max(0, buyBox.model.indexOf(s.buyMode || "Ask"))
        sellBox.currentIndex = Math.max(0, sellBox.model.indexOf(s.sellMode || "Bid"))
        weightCapField.text = String(s.shipWeightCap || 500)
        volumeCapField.text = String(s.shipVolumeCap || 500)
        sfField.text = String(s.roundTripSf || 252)
        ffField.text = String(s.roundTripFf || 136)
        showApiKey = false
        show()
        raise()
        requestActivate()
        userField.forceActiveFocus()
    }

    function closeWindow() {
        hide()
    }

    function saveAll(triggerSync) {
        backend.saveSettings(
            userField.text,
            keyField.text,
            codeField.text,
            planetField.text,
            exBox.currentText,
            buyBox.currentText,
            sellBox.currentText,
            parseFloat(weightCapField.text) || 500,
            parseFloat(volumeCapField.text) || 500,
            parseFloat(sfField.text) || 252,
            parseFloat(ffField.text) || 136
        )
        hide()
        if (triggerSync)
            backend.syncNow()
    }

    Shortcut {
        sequence: "Escape"
        enabled: settingsWin.visible && settingsWin.active
        onActivated: {
            if (activeFocusItem && activeFocusItem instanceof TextInput)
                activeFocusItem.focus = false
            else
                settingsWin.hide()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        LayoutMirroring.enabled: settingsWin.rightToLeft
        LayoutMirroring.childrenInherit: true

        // APEX Header Bar (drag to move frameless window)
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 32
            color: theme.header

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.SizeAllCursor
                onPressed: settingsWin.startSystemMove()
            }

            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 10
                spacing: 8

                Rectangle {
                    implicitWidth: 34; implicitHeight: 18
                    color: "#332a17"; border.width: 1; border.color: theme.accent
                    Label { anchors.centerIn: parent; text: "SET"; font.pixelSize: 9; font.bold: true; color: theme.accent }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("SETTINGS — FIO CONNECTION, EXCHANGE, FLEET & DISPLAY")
                    font.pixelSize: 11; font.bold: true; color: "#eef2f6"
                    elide: Text.ElideRight
                }
                ApexButton {
                    compact: true; implicitWidth: 22
                    text: "×"
                    onClicked: settingsWin.hide()
                }
            }
        }

        // Scrollable Body
        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: formCol.implicitHeight + 24
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            ColumnLayout {
                id: formCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 12
                spacing: 12

                // 1. FIO API Connection
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: fioSec.implicitHeight + 2
                    color: theme.surface
                    border.width: 1; border.color: theme.border

                    ColumnLayout {
                        id: fioSec
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                        spacing: 0

                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 24; color: theme.subHeader
                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                                Label { text: "FIO"; font.pixelSize: 10; font.bold: true; color: theme.accent }
                                Label { Layout.fillWidth: true; text: qsTr("FIO Read-Only API Connection"); font.pixelSize: 10; font.bold: true; color: "#e0e6ec" }
                                Label { text: qsTr("rest.fnar.net"); font.pixelSize: 9; color: theme.muted }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.margins: 12
                            spacing: 10

                            GridLayout {
                                Layout.fillWidth: true
                                columns: 2
                                columnSpacing: 12
                                rowSpacing: 8

                                Label { text: qsTr("FIO Username"); font.pixelSize: 11; color: theme.foreground }
                                ApexInput {
                                    id: userField
                                    Layout.fillWidth: true
                                    implicitHeight: 26
                                    placeholderText: qsTr("Your Prosperous Universe / FIO username")
                                }

                                Label { text: qsTr("FIO Read-Only API Key"); font.pixelSize: 11; color: theme.foreground }
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 6
                                    ApexInput {
                                        id: keyField
                                        Layout.fillWidth: true
                                        implicitHeight: 26
                                        placeholderText: qsTr("Paste FIO key (Allow Writes UNCHECKED)")
                                        echoMode: settingsWin.showApiKey ? TextInput.Normal : TextInput.Password
                                    }
                                    ApexButton {
                                        implicitHeight: 26
                                        text: settingsWin.showApiKey ? qsTr("HIDE") : qsTr("SHOW")
                                        onClicked: settingsWin.showApiKey = !settingsWin.showApiKey
                                    }
                                }

                                Label { text: qsTr("Company Code"); font.pixelSize: 11; color: theme.foreground }
                                ApexInput {
                                    id: codeField
                                    Layout.fillWidth: true
                                    implicitHeight: 26
                                    placeholderText: qsTr("Optional — auto-detected from FIO on sync (e.g. OPTC)")
                                }

                                Label { text: qsTr("Home Planet ID"); font.pixelSize: 11; color: theme.foreground }
                                ApexInput {
                                    id: planetField
                                    Layout.fillWidth: true
                                    implicitHeight: 26
                                    placeholderText: qsTr("Optional — auto-detected from FIO on sync (e.g. ZV-896b)")
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                text: qsTr("100% read-only: PrUn Ops never asks for your Prosperous Universe password and never sends in-game actions.")
                                font.pixelSize: 10; color: theme.muted; wrapMode: Text.Wrap
                            }
                        }
                    }
                }

                // 2. Exchange & Pricing
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: cxSec.implicitHeight + 2
                    color: theme.surface
                    border.width: 1; border.color: theme.border

                    ColumnLayout {
                        id: cxSec
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                        spacing: 0

                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 24; color: theme.subHeader
                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                                Label { text: "CX"; font.pixelSize: 10; font.bold: true; color: theme.accent }
                                Label { Layout.fillWidth: true; text: qsTr("Commodity Exchange & Valuation Modes"); font.pixelSize: 10; font.bold: true; color: "#e0e6ec" }
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            Layout.margins: 12
                            columns: 3
                            columnSpacing: 12
                            rowSpacing: 4

                            Label { text: qsTr("Active Exchange"); font.pixelSize: 10; color: theme.muted }
                            Label { text: qsTr("Buy Price Mode"); font.pixelSize: 10; color: theme.muted }
                            Label { text: qsTr("Sell Price Mode"); font.pixelSize: 10; color: theme.muted }

                            ApexSelect { id: exBox; Layout.fillWidth: true; implicitHeight: 26; model: ["AI1", "CI1", "NC1", "IC1", "CI2", "NC2"] }
                            ApexSelect { id: buyBox; Layout.fillWidth: true; implicitHeight: 26; model: ["Ask", "Bid", "Avg", "Mid"] }
                            ApexSelect { id: sellBox; Layout.fillWidth: true; implicitHeight: 26; model: ["Bid", "Ask", "Avg", "Mid"] }
                        }
                    }
                }

                // 3. Fleet & Round-Trip Defaults
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: fltSec.implicitHeight + 2
                    color: theme.surface
                    border.width: 1; border.color: theme.border

                    ColumnLayout {
                        id: fltSec
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                        spacing: 0

                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 24; color: theme.subHeader
                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                                Label { text: "FLT"; font.pixelSize: 10; font.bold: true; color: theme.accent }
                                Label { Layout.fillWidth: true; text: qsTr("Ship Hold & Round-Trip Fuel Defaults (06. TRIP)"); font.pixelSize: 10; font.bold: true; color: "#e0e6ec" }
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            Layout.margins: 12
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 8

                            ColumnLayout {
                                Layout.fillWidth: true; spacing: 3
                                Label { text: qsTr("Ship Weight Capacity (t)"); font.pixelSize: 10; color: theme.muted }
                                ApexInput { id: weightCapField; Layout.fillWidth: true; implicitHeight: 26; placeholderText: "500"; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true; spacing: 3
                                Label { text: qsTr("Ship Volume Capacity (m³)"); font.pixelSize: 10; color: theme.muted }
                                ApexInput { id: volumeCapField; Layout.fillWidth: true; implicitHeight: 26; placeholderText: "500"; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true; spacing: 3
                                Label { text: qsTr("Round-Trip STL Fuel (SF)"); font.pixelSize: 10; color: theme.muted }
                                ApexInput { id: sfField; Layout.fillWidth: true; implicitHeight: 26; placeholderText: "252"; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true; spacing: 3
                                Label { text: qsTr("Round-Trip FTL Fuel (FF)"); font.pixelSize: 10; color: theme.muted }
                                ApexInput { id: ffField; Layout.fillWidth: true; implicitHeight: 26; placeholderText: "136"; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                            }
                        }
                    }
                }

                // 4. Display Zoom & Local Data Folder
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: uiSec.implicitHeight + 2
                    color: theme.surface
                    border.width: 1; border.color: theme.border

                    ColumnLayout {
                        id: uiSec
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                        spacing: 0

                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 24; color: theme.subHeader
                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                                Label { text: "UI"; font.pixelSize: 10; font.bold: true; color: theme.accent }
                                Label { Layout.fillWidth: true; text: qsTr("Display Scale & Local Data Storage"); font.pixelSize: 10; font.bold: true; color: "#e0e6ec" }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.margins: 12
                            spacing: 10

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Label { text: qsTr("Interface Zoom:"); font.pixelSize: 11; color: theme.foreground }
                                ApexButton { compact: true; text: "−"; onClicked: backend.adjustUiZoom(-0.10) }
                                Label {
                                    Layout.preferredWidth: 46
                                    horizontalAlignment: Text.AlignHCenter
                                    text: Math.round(backend.uiZoom * 100) + "%"
                                    font.pixelSize: 11; font.bold: true; color: theme.accent
                                }
                                ApexButton { compact: true; text: "+"; onClicked: backend.adjustUiZoom(0.10) }
                                ApexButton { compact: true; text: qsTr("RESET 100%"); onClicked: backend.uiZoom = 1.0 }
                                Item { Layout.fillWidth: true }
                                Label { text: qsTr("Shortcuts: Ctrl++ / Ctrl+- / Ctrl+0"); font.pixelSize: 10; color: theme.muted }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Label { text: qsTr("Data Folder:"); font.pixelSize: 11; color: theme.foreground }
                                Label {
                                    Layout.fillWidth: true
                                    text: backend.dataDir
                                    font.pixelSize: 10; color: theme.cyan
                                    elide: Text.ElideMiddle
                                }
                                ApexButton {
                                    compact: true
                                    text: qsTr("OPEN FOLDER")
                                    onClicked: backend.openDataDirectory()
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                CheckBox {
                                    implicitHeight: 22
                                    text: qsTr("Check for GitHub updates on launch")
                                    font.pixelSize: 11
                                    checked: backend.checkUpdatesOnLaunch
                                    onToggled: backend.checkUpdatesOnLaunch = checked
                                }
                                Item { Layout.fillWidth: true }
                                ApexButton {
                                    compact: true
                                    enabled: !Boolean(backend.updateState.checking) && !Boolean(backend.updateState.downloading)
                                    text: Boolean(backend.updateState.checking) ? qsTr("CHECKING...") : qsTr("CHECK NOW")
                                    onClicked: backend.checkForUpdates(true)
                                }
                            }
                        }
                    }
                }
            }
        }

        // Bottom Action Bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 42
            color: theme.topBar
            Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: theme.border }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 8

                Label {
                    Layout.fillWidth: true
                    text: qsTr("Your plans, goals, and FIO cache persist across app upgrades.")
                    font.pixelSize: 10; color: theme.muted
                    elide: Text.ElideRight
                }
                ApexButton {
                    text: qsTr("CANCEL")
                    onClicked: settingsWin.hide()
                }
                ApexButton {
                    text: qsTr("SAVE")
                    onClicked: settingsWin.saveAll(false)
                }
                ApexButton {
                    primary: true
                    text: qsTr("SAVE & SYNC")
                    onClicked: settingsWin.saveAll(true)
                }
            }
        }
    }

    FramelessEdges {
        targetWindow: settingsWin
        borderColor: theme.border
    }
}
