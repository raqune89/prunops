import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property int subTab: 0
    property string selectedBld: ""
    property string recSortKey: ""
    property bool recSortAsc: false
    property string mktSortKey: ""
    property bool mktSortAsc: false

    function sortRows(list, key, asc) {
        if (!list || list.length === 0 || !key) return list || []
        const copy = list.slice()
        copy.sort(function(a, b) {
            if (key === "wfRep") {
                const va = Number(a.wfCostPerDay || 0) + Number(a.repairPerDay || 0)
                const vb = Number(b.wfCostPerDay || 0) + Number(b.repairPerDay || 0)
                return asc ? (va - vb) : (vb - va)
            }
            const va = a[key]
            const vb = b[key]
            if (typeof va === "number" && typeof vb === "number")
                return asc ? (va - vb) : (vb - va)
            const sa = String(va || "").toLowerCase()
            const sb = String(vb || "").toLowerCase()
            return asc ? sa.localeCompare(sb) : sb.localeCompare(sa)
        })
        return copy
    }

    function focusSearch() { searchField.forceActiveFocus() }

    function openMaterial(ticker) {
        root.subTab = 1
        root.selectedBld = ""
        bldFilterAuto.clear()
        tierBox.currentIndex = 0
        searchField.text = String(ticker || "").toUpperCase()
        runFilter()
    }

    function openBuilding(ticker) {
        root.subTab = 0
        searchField.text = ""
        tierBox.currentIndex = 0
        root.selectedBld = String(ticker || "").toUpperCase()
        bldFilterAuto.text = root.selectedBld
        runFilter()
    }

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
                    objectName: "marketToolbar"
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
                                objectName: modelData.idx === 1 ? "marketBrowserTabBtn" : ""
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
                            id: bldFilterAuto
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
                                SortHeader { Layout.preferredWidth: 42; text: qsTr("Bld"); sortKey: "building"; currentKey: root.recSortKey; ascending: root.recSortAsc; defaultAsc: true; toolTip: qsTr("Production building ticker (click any chip below for BLD buffer)."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 36; text: qsTr("Tier"); sortKey: "tier"; currentKey: root.recSortKey; ascending: root.recSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("Highest workforce tier required (PIO/SET/TECH/ENG/SCI)."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.fillWidth: true; text: qsTr("Recipe & Output"); sortKey: "outputName"; currentKey: root.recSortKey; ascending: root.recSortAsc; defaultAsc: true; toolTip: qsTr("Inputs → Outputs per batch (click any chip to open its MAT Inspector buffer)."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 36; text: qsTr("Area"); sortKey: "area"; currentKey: root.recSortKey; ascending: root.recSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Plot area footprint of the building."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 44; text: qsTr("Time"); sortKey: "hours"; currentKey: root.recSortKey; ascending: root.recSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Duration of one batch at the selected Efficiency %."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 48; text: qsTr("Bat/d"); sortKey: "batchesPerDay"; currentKey: root.recSortKey; ascending: root.recSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Number of batches completed per 24 hours."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 64; text: qsTr("Demand"); sortKey: "demand"; currentKey: root.recSortKey; ascending: root.recSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Active CX buy-order depth for the primary output."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 74; text: qsTr("Rev/d"); sortKey: "revPerDay"; currentKey: root.recSortKey; ascending: root.recSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Daily gross output revenue at active Sell Mode."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 74; text: qsTr("Inputs/d"); sortKey: "costPerDay"; currentKey: root.recSortKey; ascending: root.recSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Daily raw material input cost at active Buy Mode."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 68; text: qsTr("WF+Rep"); sortKey: "wfRep"; currentKey: root.recSortKey; ascending: root.recSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Daily workforce consumables + amortized 180-day building repair cost."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 78; text: qsTr("Net/d"); sortKey: "profitPerDay"; currentKey: root.recSortKey; ascending: root.recSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("True daily net profit per building (Rev/d − Inputs/d − WF+Rep)."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 74; text: qsTr("Net/Area"); sortKey: "profitPerArea"; currentKey: root.recSortKey; ascending: root.recSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Daily net profit per unit of plot area (key PrUn metric since every base is capped at 500 Area)."); onToggled: function(k, a) { root.recSortKey = k; root.recSortAsc = a } }
                            }
                            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 0
                                model: root.sortRows(backend.recipeLeaderboard, root.recSortKey, root.recSortAsc)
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
                                SortHeader { Layout.preferredWidth: 42; text: qsTr("Mat"); sortKey: "ticker"; currentKey: root.mktSortKey; ascending: root.mktSortAsc; defaultAsc: true; onToggled: function(k, a) { root.mktSortKey = k; root.mktSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 180; text: qsTr("Name"); sortKey: "name"; currentKey: root.mktSortKey; ascending: root.mktSortAsc; defaultAsc: true; onToggled: function(k, a) { root.mktSortKey = k; root.mktSortAsc = a } }
                                SortHeader { Layout.fillWidth: true; text: qsTr("Category"); sortKey: "category"; currentKey: root.mktSortKey; ascending: root.mktSortAsc; defaultAsc: true; onToggled: function(k, a) { root.mktSortKey = k; root.mktSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 80; text: qsTr("Ask"); sortKey: "ask"; currentKey: root.mktSortKey; ascending: root.mktSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Lowest sell order price on the CX (what you pay to buy instantly)."); onToggled: function(k, a) { root.mktSortKey = k; root.mktSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 80; text: qsTr("Bid"); sortKey: "bid"; currentKey: root.mktSortKey; ascending: root.mktSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Highest buy order price on the CX (what you receive when selling instantly)."); onToggled: function(k, a) { root.mktSortKey = k; root.mktSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 80; text: qsTr("Avg"); sortKey: "avg"; currentKey: root.mktSortKey; ascending: root.mktSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Recent FIO traded average price."); onToggled: function(k, a) { root.mktSortKey = k; root.mktSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 60; text: qsTr("Spread"); sortKey: "spreadPct"; currentKey: root.mktSortKey; ascending: root.mktSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Percentage gap between Ask and Bid ((Ask − Bid) ÷ Ask)."); onToggled: function(k, a) { root.mktSortKey = k; root.mktSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 76; text: qsTr("Supply"); sortKey: "supply"; currentKey: root.mktSortKey; ascending: root.mktSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total units currently listed for sale on the CX."); onToggled: function(k, a) { root.mktSortKey = k; root.mktSortAsc = a } }
                                SortHeader { Layout.preferredWidth: 76; text: qsTr("Demand"); sortKey: "demand"; currentKey: root.mktSortKey; ascending: root.mktSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total units requested in active CX buy orders."); onToggled: function(k, a) { root.mktSortKey = k; root.mktSortAsc = a } }
                                Label { Layout.preferredWidth: 56; text: qsTr("Shop"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                            }
                            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 0
                                model: root.sortRows(backend.marketList, root.mktSortKey, root.mktSortAsc)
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
                                            text: qsTr("+ SHOP")
                                            onClicked: backend.requestShopPicker(modelData.ticker, 10, "MKT", 2)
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
