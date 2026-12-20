import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property int subTab: 0
    property string selectedBld: ""

    function focusSearch() { searchField.forceActiveFocus() }

    function runFilter() {
        const tier = tierBox.currentIndex <= 0 ? "" : tierBox.currentText
        backend.filterExplorer(
            searchField.text,
            root.selectedBld,
            tier,
            liquidCheck.checked,
            parseFloat(effField.text) || 100.0
        )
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

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: theme.surface
            border.width: 1
            border.color: theme.border

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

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
                            text: qsTr("Net Profit/Area (after workforce burn + 180d repair) · %1 Buy %2 / Sell %3")
                                  .arg(backend.exchange).arg(backend.buyMode).arg(backend.sellMode)
                            font.pixelSize: 10; color: theme.cyan
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 28
                    color: theme.subHeader

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 10

                        Repeater {
                            model: [
                                { idx: 0, label: qsTr("Recipe Net-Profit Leaderboard") },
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
                            Layout.preferredWidth: 160
                            placeholderText: qsTr("Search item/recipe...")
                            onTextChanged: root.runFilter()
                        }

                        Label { visible: root.subTab === 0; text: qsTr("Bld:"); font.pixelSize: 10; color: theme.muted }
                        ApexAutoComplete {
                            visible: root.subTab === 0
                            Layout.preferredWidth: 136
                            items: backend.availableBuildings
                            placeholderText: qsTr("Type bld (FRM, FP)...")
                            allowClear: true
                            onPicked: function(ticker) {
                                root.selectedBld = ticker
                                root.runFilter()
                            }
                        }

                        Label { visible: root.subTab === 0; text: qsTr("Tier:"); font.pixelSize: 10; color: theme.muted }
                        ApexSelect {
                            id: tierBox
                            visible: root.subTab === 0
                            Layout.preferredWidth: 66
                            model: ["ALL", "PIO", "SET", "TECH", "ENG", "SCI"]
                            onActivated: root.runFilter()
                        }

                        CheckBox {
                            id: liquidCheck
                            visible: root.subTab === 0
                            implicitHeight: 22
                            text: qsTr("Liquid Only")
                            font.pixelSize: 10
                            checked: true
                            onToggled: root.runFilter()
                        }

                        Label { visible: root.subTab === 0; text: qsTr("Eff%:"); font.pixelSize: 10; color: theme.muted }
                        ApexInput {
                            id: effField
                            visible: root.subTab === 0
                            Layout.preferredWidth: 46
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

                    // TAB 0: Visual APEX Recipe Net-Profit Leaderboard (36x36 square tiles + output name + Bat/d + Demand)
                    Item {
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 6
                            spacing: 0

                            RowLayout {
                                Layout.fillWidth: true
                                implicitHeight: 20
                                spacing: 8
                                Label { Layout.preferredWidth: 42; text: qsTr("Bld"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.preferredWidth: 36; text: qsTr("Tier"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                                Label { Layout.fillWidth: true; text: qsTr("Recipe & Output"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.preferredWidth: 36; text: qsTr("Area"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 44; text: qsTr("Time"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 48; text: qsTr("Bat/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 64; text: qsTr("Demand"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 74; text: qsTr("Rev/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 74; text: qsTr("Inputs/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 68; text: qsTr("WF+Rep"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 78; text: qsTr("Net/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 74; text: qsTr("Net/Area"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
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
                                    height: 44
                                    color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                    RowLayout {
                                        anchors.fill: parent
                                        spacing: 8
                                        Item {
                                            Layout.preferredWidth: 42
                                            implicitHeight: 36
                                            TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.building; category: "building"; tileSize: 36 }
                                        }
                                        Label {
                                            Layout.preferredWidth: 36
                                            text: modelData.tier
                                            font.pixelSize: 9; font.bold: true; horizontalAlignment: Text.AlignHCenter
                                            color: modelData.tier === "PIO" ? theme.green
                                                 : (modelData.tier === "SET" ? theme.cyan : theme.muted)
                                        }
                                        // 36x36 square PrUn item recipe row + output item name
                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 10
                                            RecipeChips {
                                                inputs: modelData.inputs || []
                                                outputs: modelData.outputs || []
                                                tileSize: 36
                                            }
                                            Label {
                                                Layout.fillWidth: true
                                                text: modelData.outputName || ""
                                                font.pixelSize: 11
                                                color: theme.muted
                                                elide: Text.ElideRight
                                            }
                                        }
                                        Label { Layout.preferredWidth: 36; text: String(modelData.area); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 44; text: root.fmtDec(modelData.hours, 1) + "h"; font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 48; text: root.fmtDec(modelData.batchesPerDay, 1); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 64; text: root.fmtInt(modelData.demand); font.pixelSize: 11; color: theme.cyan; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 74; text: root.fmtInt(modelData.revPerDay); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 74; text: root.fmtInt(modelData.costPerDay); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 68; text: root.fmtInt(Number(modelData.wfCostPerDay || 0) + Number(modelData.repairPerDay || 0)); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                        Label {
                                            Layout.preferredWidth: 78
                                            text: root.fmtInt(modelData.profitPerDay)
                                            font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                            color: Number(modelData.profitPerDay) >= 0 ? theme.green : theme.red
                                        }
                                        Label {
                                            Layout.preferredWidth: 74
                                            text: root.fmtDec(modelData.profitPerArea, 1)
                                            font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                            color: Number(modelData.profitPerArea) >= 0 ? theme.accent : theme.red
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // TAB 1: CX Market Browser (34x34 square PrUn tiles)
                    Item {
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 6
                            spacing: 0

                            RowLayout {
                                Layout.fillWidth: true
                                implicitHeight: 20
                                spacing: 8
                                Label { Layout.preferredWidth: 42; text: qsTr("Mat"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.preferredWidth: 180; text: qsTr("Name"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.fillWidth: true; text: qsTr("Category"); font.pixelSize: 10; color: theme.muted }
                                Label { Layout.preferredWidth: 80; text: qsTr("Ask"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 80; text: qsTr("Bid"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 80; text: qsTr("Avg"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 60; text: qsTr("Spread"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 76; text: qsTr("Supply"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 76; text: qsTr("Demand"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 56; text: qsTr("Shop"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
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
                                    height: 40
                                    color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                    RowLayout {
                                        anchors.fill: parent
                                        spacing: 8
                                        Item { Layout.preferredWidth: 42; implicitHeight: 34; TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; category: modelData.category; tileSize: 34 } }
                                        Label { Layout.preferredWidth: 180; text: modelData.name; font.pixelSize: 11; elide: Text.ElideRight }
                                        Label { Layout.fillWidth: true; text: modelData.category; font.pixelSize: 10; color: theme.muted; elide: Text.ElideRight }
                                        Label { Layout.preferredWidth: 80; text: Number(modelData.ask) > 0 ? root.fmtDec(modelData.ask, 1) : "—"; font.pixelSize: 11; color: theme.red; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 80; text: Number(modelData.bid) > 0 ? root.fmtDec(modelData.bid, 1) : "—"; font.pixelSize: 11; color: theme.green; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 80; text: Number(modelData.avg) > 0 ? root.fmtDec(modelData.avg, 1) : "—"; font.pixelSize: 11; color: theme.accent; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 60; text: root.fmtDec(modelData.spreadPct, 1) + "%"; font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 76; text: root.fmtInt(modelData.supply); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 76; text: root.fmtInt(modelData.demand); font.pixelSize: 11; color: theme.cyan; horizontalAlignment: Text.AlignRight }
                                        ApexButton {
                                            Layout.preferredWidth: 56
                                            compact: true
                                            text: qsTr("+10")
                                            onClicked: backend.addShoppingItem(modelData.ticker, 10, "MKT", 2)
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
}
