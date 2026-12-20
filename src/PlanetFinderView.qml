import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal planCreated()

    function focusSearch() { queryField.forceActiveFocus() }

    function runSearch() {
        const jumpsVal = maxJumpsBox.currentIndex === 0 ? 99 : parseInt(maxJumpsBox.currentText)
        const cogcVal = cogcBox.currentIndex === 0 ? "" : cogcBox.currentText
        backend.searchPlanets(
            queryField.text,
            resField.text,
            parseFloat(minConcField.text) || 0,
            fertileCheck.checked,
            normalCheck.checked,
            cogcVal,
            isNaN(jumpsVal) ? 99 : jumpsVal
        )
    }

    function fmtDec(v, d) {
        const _lang = translator.language
        return Number(v || 0).toLocaleString(Qt.locale(), 'f', d)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        // Top Filter Tile
        ApexTile {
            Layout.fillWidth: true
            implicitHeight: filterBody.implicitHeight + 34
            cmd: "PLI"
            title: qsTr("Galaxy Planet Finder")
            metaText: qsTr("%1 planets indexed · Hub %2").arg(backend.galaxyPlanetCount).arg(backend.exchange)
            metaColor: backend.galaxyPlanetCount > 100 ? theme.green : theme.yellow

            ColumnLayout {
                id: filterBody
                anchors.fill: parent
                anchors.margins: 6
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    ApexInput {
                        id: queryField
                        Layout.preferredWidth: 160
                        placeholderText: qsTr("Planet name or ID...")
                        onTextChanged: root.runSearch()
                    }
                    ApexInput {
                        id: resField
                        Layout.preferredWidth: 96
                        placeholderText: qsTr("Res (H2O, FEO)")
                        onTextChanged: root.runSearch()
                    }
                    ApexInput {
                        id: minConcField
                        Layout.preferredWidth: 64
                        placeholderText: qsTr("Min %")
                        inputMethodHints: Qt.ImhFormattedNumbersOnly
                        onTextChanged: root.runSearch()
                    }
                    Label { text: qsTr("Jumps ≤"); font.pixelSize: 10; color: theme.muted }
                    ApexSelect {
                        id: maxJumpsBox
                        Layout.preferredWidth: 64
                        model: ["Any", "1", "2", "3", "4", "5", "8", "12"]
                        onActivated: root.runSearch()
                    }
                    Label { text: qsTr("COGC"); font.pixelSize: 10; color: theme.muted }
                    ApexSelect {
                        id: cogcBox
                        Layout.preferredWidth: 144
                        model: ["Any", "AGRICULTURE", "FOOD_INDUSTRIES", "RESOURCE_EXTRACTION", "METALLURGY", "MANUFACTURING", "CHEMISTRY", "CONSTRUCTION", "ELECTRONICS", "FUEL_REFINING"]
                        onActivated: root.runSearch()
                    }
                    CheckBox {
                        id: fertileCheck
                        implicitHeight: 22
                        text: qsTr("Fertile")
                        font.pixelSize: 10
                        onToggled: root.runSearch()
                    }
                    CheckBox {
                        id: normalCheck
                        implicitHeight: 22
                        text: qsTr("Normal Env")
                        font.pixelSize: 10
                        onToggled: root.runSearch()
                    }

                    Item { Layout.fillWidth: true }

                    ApexButton {
                        primary: true
                        enabled: !backend.syncingGalaxy
                        text: backend.syncingGalaxy ? qsTr("SYNCING GALAXY...") : qsTr("SYNC 4,576 PLANETS")
                        onClicked: backend.syncGalaxy()
                    }
                }
            }
        }

        // Results Table Tile
        ApexTile {
            Layout.fillWidth: true
            Layout.fillHeight: true
            cmd: "RES"
            title: qsTr("Matching Planets")
            metaText: qsTr("%1 shown (ranked by jumps to %2)").arg(backend.planetSearchResults.length).arg(backend.exchange)
            metaColor: theme.cyan

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 6
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    implicitHeight: 20
                    spacing: 8
                    Label { Layout.preferredWidth: 68; text: qsTr("ID"); font.pixelSize: 10; color: theme.muted }
                    Label { Layout.preferredWidth: 120; text: qsTr("Planet"); font.pixelSize: 10; color: theme.muted }
                    Label { Layout.preferredWidth: 44; text: qsTr("Jmp"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    Label { Layout.preferredWidth: 56; text: qsTr("Fert %"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    Label { Layout.preferredWidth: 60; text: qsTr("Env"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                    Label { Layout.preferredWidth: 138; text: qsTr("G / T / P"); font.pixelSize: 10; color: theme.muted }
                    Label { Layout.preferredWidth: 128; text: qsTr("Active COGC"); font.pixelSize: 10; color: theme.muted }
                    Label { Layout.fillWidth: true; text: qsTr("Deposits"); font.pixelSize: 10; color: theme.muted }
                    Item { Layout.preferredWidth: 66 }
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 0
                    model: backend.planetSearchResults
                    delegate: Rectangle {
                        required property int index
                        required property var modelData
                        width: ListView.view.width
                        height: 24
                        color: index % 2 === 1 ? theme.rowAlt : "transparent"

                        Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                        RowLayout {
                            anchors.fill: parent
                            spacing: 8
                            Label { Layout.preferredWidth: 68; text: modelData.naturalId; font.pixelSize: 11; font.bold: true; color: theme.cyan }
                            Label { Layout.preferredWidth: 120; text: modelData.name; font.pixelSize: 11; elide: Text.ElideRight }
                            Label {
                                Layout.preferredWidth: 44
                                text: Number(modelData.jumps) >= 0 ? String(modelData.jumps) : "—"
                                font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                color: Number(modelData.jumps) >= 0 && Number(modelData.jumps) <= 2 ? theme.green : theme.accent
                            }
                            Label {
                                Layout.preferredWidth: 56
                                text: modelData.fertile ? (root.fmtDec(modelData.fertilityPct, 0) + "%") : "—"
                                font.pixelSize: 11; horizontalAlignment: Text.AlignRight
                                color: modelData.fertile ? theme.green : theme.muted
                            }
                            Label {
                                Layout.preferredWidth: 60
                                text: modelData.normalEnv ? qsTr("NORMAL") : qsTr("HARSH")
                                font.pixelSize: 9; font.bold: true; horizontalAlignment: Text.AlignHCenter
                                color: modelData.normalEnv ? theme.green : theme.yellow
                            }
                            Label {
                                Layout.preferredWidth: 138
                                text: root.fmtDec(modelData.gravity, 2) + "g · " + root.fmtDec(modelData.temperature, 0) + "°C · " + root.fmtDec(modelData.pressure, 1) + "b"
                                font.pixelSize: 10; color: theme.muted
                            }
                            Label {
                                Layout.preferredWidth: 128
                                text: modelData.cogc
                                font.pixelSize: 10; elide: Text.ElideRight
                                color: modelData.cogc !== "None" ? theme.accent : theme.muted
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.resources
                                font.pixelSize: 10; color: theme.foreground; elide: Text.ElideRight
                            }
                            ApexButton {
                                Layout.preferredWidth: 64
                                primary: true
                                text: qsTr("+ PLAN")
                                onClicked: {
                                    backend.createPlan(modelData.name + " Plan", modelData.naturalId)
                                    root.planCreated()
                                }
                            }
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    Layout.topMargin: 10
                    visible: backend.planetSearchResults.length === 0
                    text: backend.galaxyPlanetCount <= 10
                          ? qsTr("Click 'SYNC 4,576 PLANETS' above to download & cache the full galaxy index (~2 MB compacted).")
                          : qsTr("No planets match the current filters.")
                    color: theme.muted
                    font.pixelSize: 11
                    wrapMode: Text.Wrap
                }
            }
        }
    }
}
