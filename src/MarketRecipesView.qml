import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property int subTab: 0

    function focusSearch() { searchField.forceActiveFocus() }

    function runFilter() {
        const bld = bldFilterBox.currentIndex <= 0 ? "" : bldFilterBox.currentText
        backend.filterExplorer(searchField.text, bld, parseFloat(effField.text) || 100.0)
    }

    function fmtInt(v) {
        const _lang = translator.language
        return Math.round(Number(v || 0)).toLocaleString(Qt.locale(), 'f', 0)
    }

    function fmtDec(v, d) {
        const _lang = translator.language
        return Number(v || 0).toLocaleString(Qt.locale(), 'f', d)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        // Main Slate-Blue Headered Explorer Buffer
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: theme.surface
            border.width: 1
            border.color: theme.border

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Slate-blue header
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 23
                    color: theme.header

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 7
                        anchors.rightMargin: 7
                        spacing: 6
                        Label { text: qsTr("MARKET & RECIPE EXPLORER"); font.pixelSize: 10; font.bold: true; font.letterSpacing: 0.4; color: "#e2e8ed" }
                        Label { text: "CXM"; font.pixelSize: 9; color: "#7f96a6" }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: qsTr("Exchange %1 · Buy %2 / Sell %3").arg(backend.exchange).arg(backend.buyMode).arg(backend.sellMode)
                            font.pixelSize: 10; color: theme.cyan
                        }
                    }
                }

                // Sub-tabs + Filter controls strip
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 28
                    color: theme.subHeader

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 12

                        Repeater {
                            model: [
                                { idx: 0, label: qsTr("Recipe Profit Leaderboard") },
                                { idx: 1, label: qsTr("CX Market Browser") }
                            ]
                            delegate: Item {
                                id: expTab
                                required property var modelData
                                readonly property bool active: root.subTab === modelData.idx
                                implicitHeight: 28
                                implicitWidth: expLbl.implicitWidth + 4

                                Label {
                                    id: expLbl
                                    anchors.centerIn: parent
                                    text: modelData.label
                                    font.pixelSize: 10
                                    font.bold: expTab.active
                                    color: expTab.active ? "#ececec" : theme.muted
                                }
                                Rectangle {
                                    visible: expTab.active
                                    anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                                    height: 2; color: theme.accent
                                }
                                MouseArea { anchors.fill: parent; onClicked: root.subTab = modelData.idx }
                            }
                        }

                        Item { Layout.fillWidth: true }

                        ApexInput {
                            id: searchField
                            Layout.preferredWidth: 180
                            placeholderText: qsTr("Search ticker, recipe, category...")
                            onTextChanged: root.runFilter()
                        }

                        Label { visible: root.subTab === 0; text: qsTr("Bld:"); font.pixelSize: 10; color: theme.muted }
                        ApexSelect {
                            id: bldFilterBox
                            visible: root.subTab === 0
                            Layout.preferredWidth: 84
                            model: {
                                const out = ["ALL"]
                                const blds = backend.availableBuildings || []
                                for (let i = 0; i < blds.length; ++i) out.push(blds[i].ticker)
                                return out
                            }
                            onActivated: root.runFilter()
                        }

                        Label { visible: root.subTab === 0; text: qsTr("Eff %:"); font.pixelSize: 10; color: theme.muted }
                        ApexInput {
                            id: effField
                            visible: root.subTab === 0
                            Layout.preferredWidth: 54
                            text: "100"
                            inputMethodHints: Qt.ImhFormattedNumbersOnly
                            onTextChanged: root.runFilter()
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: root.subTab

                    // TAB 0: Recipe Profit Leaderboard
                    Item {
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 6
                            spacing: 0

                            RowLayout {
                                Layout.fillWidth: true
                                implicitHeight: 20
                                spacing: 8
                                Label { Layout.preferredWidth: 46; text: qsTr("Bld"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.preferredWidth: 46; text: qsTr("Out"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.fillWidth: true; text: qsTr("Recipe"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.preferredWidth: 44; text: qsTr("Area"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 52; text: qsTr("Hrs"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 64; text: qsTr("Bat/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 86; text: qsTr("Rev/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 86; text: qsTr("Inputs/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 90; text: qsTr("Gross/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 84; text: qsTr("Profit/Area"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            }
                            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 0
                                model: backend.recipeLeaderboard
                                delegate: Rectangle {
                                    required property int index
                                    required property var modelData
                                    width: ListView.view.width
                                    height: 23
                                    color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                    RowLayout {
                                        anchors.fill: parent
                                        spacing: 8
                                        Item { Layout.preferredWidth: 46; implicitHeight: 17; TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.building; category: "building" } }
                                        Item { Layout.preferredWidth: 46; implicitHeight: 17; TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.output } }
                                        Label { Layout.fillWidth: true; text: modelData.recipe; font.pixelSize: 11; elide: Text.ElideRight }
                                        Label { Layout.preferredWidth: 44; text: String(modelData.area); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 52; text: root.fmtDec(modelData.hours, 1) + "h"; font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 64; text: root.fmtDec(modelData.batchesPerDay, 2); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 86; text: root.fmtInt(modelData.revPerDay); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 86; text: root.fmtInt(modelData.costPerDay); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                        Label {
                                            Layout.preferredWidth: 90
                                            text: root.fmtInt(modelData.profitPerDay)
                                            font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                            color: Number(modelData.profitPerDay) >= 0 ? theme.green : theme.red
                                        }
                                        Label {
                                            Layout.preferredWidth: 84
                                            text: root.fmtDec(modelData.profitPerArea, 1)
                                            font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                            color: Number(modelData.profitPerArea) >= 0 ? theme.accent : theme.red
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // TAB 1: CX Market Browser
                    Item {
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 6
                            spacing: 0

                            RowLayout {
                                Layout.fillWidth: true
                                implicitHeight: 20
                                spacing: 8
                                Label { Layout.preferredWidth: 46; text: qsTr("Mat"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.preferredWidth: 170; text: qsTr("Name"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.fillWidth: true; text: qsTr("Category"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.preferredWidth: 84; text: qsTr("Ask"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 84; text: qsTr("Bid"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 84; text: qsTr("Avg"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 64; text: qsTr("Spread"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 80; text: qsTr("Supply"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 80; text: qsTr("Demand"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            }
                            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 0
                                model: backend.marketList
                                delegate: Rectangle {
                                    required property int index
                                    required property var modelData
                                    width: ListView.view.width
                                    height: 23
                                    color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                    RowLayout {
                                        anchors.fill: parent
                                        spacing: 8
                                        Item { Layout.preferredWidth: 46; implicitHeight: 17; TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; category: modelData.category } }
                                        Label { Layout.preferredWidth: 170; text: modelData.name; font.pixelSize: 11; elide: Text.ElideRight }
                                        Label { Layout.fillWidth: true; text: modelData.category; font.pixelSize: 10; color: theme.muted; elide: Text.ElideRight }
                                        Label { Layout.preferredWidth: 84; text: Number(modelData.ask) > 0 ? root.fmtDec(modelData.ask, 1) : "—"; font.pixelSize: 11; color: theme.red; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 84; text: Number(modelData.bid) > 0 ? root.fmtDec(modelData.bid, 1) : "—"; font.pixelSize: 11; color: theme.green; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 84; text: Number(modelData.avg) > 0 ? root.fmtDec(modelData.avg, 1) : "—"; font.pixelSize: 11; color: theme.accent; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 64; text: root.fmtDec(modelData.spreadPct, 1) + "%"; font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 80; text: root.fmtInt(modelData.supply); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 80; text: root.fmtInt(modelData.demand); font.pixelSize: 11; color: theme.cyan; horizontalAlignment: Text.AlignRight }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
