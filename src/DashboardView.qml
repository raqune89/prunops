import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal openTripPlanner()

    property string burnSortKey: ""
    property bool burnSortAsc: true
    property int prodRepTab: 0 // 0 = Production Lines, 1 = Repairs
    property string repSortKey: ""
    property bool repSortAsc: true

    function sortRows(list, key, asc) {
        if (!list || list.length === 0 || !key) return list || []
        const copy = list.slice()
        copy.sort(function(a, b) {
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

    function fmtInt(v) {
        const _lang = translator.language
        return Math.round(Number(v || 0)).toLocaleString(Qt.locale(), 'f', 0)
    }

    function fmtDec(v, d) {
        const _lang = translator.language
        return Number(v || 0).toLocaleString(Qt.locale(), 'f', d)
    }

    // Full-viewport APEX tiled grid (zero empty bottom canvas)
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        // Compact APEX KPI Strip (50px)
        GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: 4
            rowSpacing: 4

            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Spendable Cash (%1)").arg(backend.currencyCode)
                value: root.fmtInt(backend.kpis.spendableAic)
                subtitle: qsTr("Liquid")
                accentColor: theme.accent
                toolTip: qsTr("Your current liquid currency balance at the Commodity Exchange.")
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Daily Net Profit")
                value: root.fmtInt(backend.kpis.dailyCashflow) + " /d"
                subtitle: qsTr("Active empire")
                accentColor: Number(backend.kpis.dailyCashflow || 0) >= 0 ? theme.green : theme.red
                toolTip: qsTr("Combined daily net profit across all plans marked 'Include in Empire Rollup' in 02. PLAN (after inputs, workforce, and 180d repairs).")
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Liquidation Value")
                value: root.fmtInt(backend.kpis.liquidationValue)
                subtitle: qsTr("Cash + Inv + CapEx")
                accentColor: theme.cyan
                toolTip: qsTr("Estimated total net worth: Spendable Cash + Live Inventories (valued at Bid) + Active Empire Building CapEx.")
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Next Plan Funded")
                value: root.fmtDec(backend.kpis.waveFundedPct, 1) + "%"
                subtitle: qsTr("Goals %1/%2").arg(backend.kpis.goalsDone || 0).arg(backend.kpis.goalsTotal || 0)
                accentColor: Number(backend.kpis.waveFundedPct || 0) >= 100 ? theme.green : theme.yellow
                toolTip: qsTr("How much of the currently selected plan's construction shopping list in 02. PLAN your liquid cash can afford right now.")
            }
        }

        // Upper Tiled Row: BURN (Left) | FLT + PROD (Right)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 460
            spacing: 4

            ApexTile {
                objectName: "opsBurnTile"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 740
                cmd: "XIT BURN"
                title: qsTr("Live Burn, Queued Inputs & Safe-to-Sell")
                metaText: qsTr("Reserve: 7d local WF · 1d prod + Queue")

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        implicitHeight: 20
                        spacing: 6
                        SortHeader { Layout.preferredWidth: 42; Layout.fillWidth: false; text: qsTr("Mat"); sortKey: "ticker"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; defaultAsc: true; toolTip: qsTr("Material ticker (click any chip below to open its MAT Inspector buffer)."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 56; text: qsTr("Role"); sortKey: "role"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("WF = Workforce consumable, PROD = Production input, BOTH = Used by both workforce and factories."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 56; text: qsTr("Stock"); sortKey: "stock"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total units currently sitting in your Base Store."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 56; text: qsTr("Queued"); sortKey: "queued"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Units still needed by queued (not yet started) production orders. Running orders already deducted their inputs."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 54; text: qsTr("Use/d"); sortKey: "dailyBurn"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Combined daily consumption from live workforce + active production lines."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 48; text: qsTr("Days"); sortKey: "daysLeft"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Days of stock remaining at current burn rate (∞ if locally net-positive)."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 72; text: qsTr("Status"); sortKey: "status"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("SHORT Q! = Stock below queued inputs, RESTOCK! = <7d left, WATCH = 7–14d left, OK = ≥14d."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 64; text: qsTr("Safe Sell"); sortKey: "safeSell"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Maximum surplus you can export right now without starving workers (keeps 7d local WF + Queued/1d prod reserve)."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 60; text: qsTr("14d Buy"); sortKey: "buy14d"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Units needed to top this imported material back up to a 14-day buffer."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 74; text: qsTr("Buy Cost"); sortKey: "restockCost"; currentKey: root.burnSortKey; ascending: root.burnSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Estimated CX cost to buy the 14d restock quantity at your Buy Price Mode."); onToggled: function(k, a) { root.burnSortKey = k; root.burnSortAsc = a } }
                        SortHeader { Layout.preferredWidth: 28; Layout.fillWidth: false; text: qsTr("Shop"); horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("Click '+' on any row to add a custom or quick-stepped amount to your 06. TRIP shopping list.") }
                    }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 0
                        model: root.sortRows(backend.burnList, root.burnSortKey, root.burnSortAsc)
                        delegate: Rectangle {
                            required property int index
                            required property var modelData
                            objectName: modelData.ticker === "COF" ? "opsBurnCofRow" : ""
                            width: ListView.view.width
                            height: 40
                            color: index % 2 === 1 ? theme.rowAlt : "transparent"

                            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                            RowLayout {
                                anchors.fill: parent
                                spacing: 6
                                Item {
                                    Layout.preferredWidth: 42
                                    Layout.fillWidth: false
                                    implicitHeight: 34
                                    TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; tileSize: 34 }
                                }
                                Label {
                                    Layout.fillWidth: true; Layout.preferredWidth: 56
                                    text: modelData.role || "WF"
                                    font.pixelSize: 9; font.bold: true; horizontalAlignment: Text.AlignHCenter
                                    color: modelData.role === "PROD" ? theme.cyan : (modelData.role === "WF+PROD" ? theme.accent : theme.muted)
                                }
                                Label { Layout.fillWidth: true; Layout.preferredWidth: 56; text: root.fmtInt(modelData.stock); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                Label {
                                    Layout.fillWidth: true; Layout.preferredWidth: 56
                                    text: Number(modelData.queued || 0) > 0 ? root.fmtInt(modelData.queued) : "—"
                                    font.pixelSize: 11; font.bold: Number(modelData.queued || 0) > Number(modelData.stock || 0); horizontalAlignment: Text.AlignRight
                                    color: Number(modelData.queued || 0) > Number(modelData.stock || 0) ? theme.red : theme.cyan
                                }
                                Label { Layout.fillWidth: true; Layout.preferredWidth: 54; text: root.fmtDec(modelData.dailyBurn, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.fillWidth: true; Layout.preferredWidth: 48; text: Number(modelData.daysLeft || 0) > 900 ? "∞" : root.fmtDec(modelData.daysLeft, 1); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight }
                                Label {
                                    Layout.fillWidth: true; Layout.preferredWidth: 72
                                    text: modelData.status
                                    font.bold: true; font.pixelSize: 10; horizontalAlignment: Text.AlignHCenter
                                    color: (modelData.status === "RESTOCK!" || modelData.status === "SHORT Q!") ? theme.red
                                         : (modelData.status === "WATCH" ? theme.yellow
                                         : (modelData.status === "HOLDING" ? theme.cyan : theme.green))
                                }
                                Label {
                                    Layout.fillWidth: true; Layout.preferredWidth: 64
                                    text: Number(modelData.safeSell || 0) > 0 ? root.fmtInt(modelData.safeSell) : "0"
                                    font.pixelSize: 11; font.bold: Number(modelData.safeSell || 0) > 0; horizontalAlignment: Text.AlignRight
                                    color: Number(modelData.safeSell || 0) > 0 ? theme.green : theme.muted
                                }
                                Label { Layout.fillWidth: true; Layout.preferredWidth: 60; text: root.fmtInt(modelData.buy14d); font.pixelSize: 11; color: Number(modelData.buy14d || 0) > 0 ? theme.foreground : theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.fillWidth: true; Layout.preferredWidth: 74; text: root.fmtInt(modelData.restockCost); font.pixelSize: 11; font.bold: Number(modelData.restockCost || 0) > 0; horizontalAlignment: Text.AlignRight; color: Number(modelData.restockCost || 0) > 0 ? theme.accent : theme.muted }
                                Item {
                                    Layout.preferredWidth: 28; Layout.fillWidth: false; implicitHeight: 22
                                    ApexButton {
                                        anchors.centerIn: parent
                                        visible: Number(modelData.buy14d || 0) > 0
                                        compact: true; implicitWidth: 24; text: "+"
                                        onClicked: backend.requestShopPicker(
                                                       modelData.ticker,
                                                       Number(modelData.buy14d),
                                                       "BURN",
                                                       (modelData.status === "SHORT Q!" || modelData.status === "RESTOCK!") ? 0 : 1)
                                    }
                                }
                            }
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: backend.burnList.length === 0
                        text: qsTr("No burn data synced yet. Press R to sync FIO.")
                        color: theme.muted; font.pixelSize: 11; wrapMode: Text.Wrap
                    }
                }
            }

            // Right Column: FLT & PROD
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 640
                spacing: 4

                ApexTile {
                    objectName: "opsFleetTile"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: 130
                    cmd: "FLT"
                    title: qsTr("Fleet")

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true
                            implicitHeight: 20
                            spacing: 6
                            Label { Layout.preferredWidth: 118; text: qsTr("Name"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.preferredWidth: 52; text: qsTr("Fuel"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.preferredWidth: 46; text: "SF"; font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 40; text: "FF"; font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 32; text: qsTr("Jmp"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 52; text: qsTr("Status"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                            Label { Layout.fillWidth: true; text: qsTr("Location"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.preferredWidth: 36; text: ""; font.pixelSize: 10 }
                        }
                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 0
                            model: backend.fleetList
                            delegate: Rectangle {
                                id: fleetRow
                                required property int index
                                required property var modelData
                                width: ListView.view.width
                                height: 25
                                color: (fleetRowMouse.containsMouse && Boolean(modelData.isShip)) ? "#2d3138"
                                     : (index % 2 === 1 ? theme.rowAlt : "transparent")

                                Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                MouseArea {
                                    id: fleetRowMouse
                                    anchors.fill: parent
                                    enabled: Boolean(fleetRow.modelData.isShip) && (fleetRow.modelData.registration || "").length > 0
                                    hoverEnabled: true
                                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                    onClicked: backend.requestInspect("SHP", fleetRow.modelData.registration)
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 6
                                    Label {
                                        Layout.preferredWidth: 118
                                        text: modelData.name
                                        font.pixelSize: 11; color: theme.green; elide: Text.ElideRight
                                    }
                                    Column {
                                        Layout.preferredWidth: 52
                                        spacing: 2
                                        Rectangle {
                                            width: 48; height: 6; color: "#191b1e"; border.width: 1; border.color: "#4a4f55"
                                            Rectangle {
                                                anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                                width: Math.max(0, Math.min(1, Number(modelData.sf || 0) / 1500.0)) * (parent.width - 2)
                                                color: theme.accent
                                            }
                                        }
                                        Rectangle {
                                            width: 48; height: 6; color: "#191b1e"; border.width: 1; border.color: "#4a4f55"
                                            Rectangle {
                                                anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                                width: Math.max(0, Math.min(1, Number(modelData.ff || 0) / 300.0)) * (parent.width - 2)
                                                color: theme.cyan
                                            }
                                        }
                                    }
                                    Label { Layout.preferredWidth: 46; text: root.fmtInt(modelData.sf); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                    Label { Layout.preferredWidth: 40; text: root.fmtInt(modelData.ff); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                    Label { Layout.preferredWidth: 32; text: String(modelData.jumps); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                    Label {
                                        Layout.preferredWidth: 52
                                        text: modelData.status
                                        font.bold: true; font.pixelSize: 10; horizontalAlignment: Text.AlignHCenter
                                        color: modelData.status === "READY" ? theme.green : theme.yellow
                                    }
                                    Label { Layout.fillWidth: true; text: modelData.location; font.pixelSize: 11; elide: Text.ElideRight; color: theme.cyan }
                                    Item {
                                        Layout.preferredWidth: 36; implicitHeight: 20
                                        ApexButton {
                                            anchors.centerIn: parent
                                            visible: Boolean(modelData.isShip)
                                            compact: true
                                            text: qsTr("EDIT")
                                            onClicked: {
                                                shipRenamePopup.targetReg = modelData.registration || ""
                                                shipRenameField.text = modelData.customName || ""
                                                shipRenamePopup.open()
                                                shipRenameField.forceActiveFocus()
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // Tabbed Production Lines & Automated Repair Tracker Tile
                Rectangle {
                    objectName: "opsProdRepairsTile"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: 260
                    color: theme.surface
                    border.width: 1
                    border.color: theme.border

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        // APEX Tile Header with PROD | REPAIRS sub-tabs
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 24
                            color: theme.header

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                spacing: 10

                                Repeater {
                                    model: [
                                        { idx: 0, label: qsTr("PRODUCTION LINES"), badge: "PROD", urgent: false, watch: false },
                                        {
                                            idx: 1,
                                            label: Number(backend.repairSummary.dueCount || 0) > 0
                                                   ? qsTr("REPAIRS (%1 DUE)").arg(backend.repairSummary.dueCount)
                                                   : (Number(backend.repairSummary.watchCount || 0) > 0
                                                      ? qsTr("REPAIRS (%1 WATCH)").arg(backend.repairSummary.watchCount)
                                                      : qsTr("REPAIRS")),
                                            badge: "REP",
                                            urgent: Number(backend.repairSummary.dueCount || 0) > 0,
                                            watch: Number(backend.repairSummary.watchCount || 0) > 0
                                        }
                                    ]
                                    delegate: Item {
                                        required property var modelData
                                        objectName: modelData.idx === 1 ? "opsRepairsTabBtn" : "opsProdTabBtn"
                                        readonly property bool active: root.prodRepTab === modelData.idx
                                        implicitWidth: tabRow.implicitWidth + 6
                                        implicitHeight: 24

                                        RowLayout {
                                            id: tabRow
                                            anchors.centerIn: parent
                                            spacing: 4
                                            Label {
                                                text: modelData.label
                                                font.pixelSize: 10
                                                font.bold: true
                                                color: modelData.urgent ? theme.red
                                                     : (modelData.watch ? theme.yellow
                                                     : (active ? "#e8eef2" : "#8da1b0"))
                                            }
                                            Label {
                                                text: modelData.badge
                                                font.pixelSize: 9
                                                color: "#7f96a6"
                                            }
                                        }
                                        Rectangle {
                                            visible: active
                                            anchors.left: parent.left
                                            anchors.right: parent.right
                                            anchors.bottom: parent.bottom
                                            height: 2
                                            color: modelData.urgent ? theme.red : theme.accent
                                        }
                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: root.prodRepTab = modelData.idx
                                        }
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                Label {
                                    visible: root.prodRepTab === 1 && backend.repairList.length > 0
                                    text: Number(backend.repairSummary.dueCount || 0) > 0
                                          ? qsTr("Due net: %1 %2").arg(root.fmtInt(backend.repairSummary.dueCostAic)).arg(backend.currencyCode)
                                          : qsTr("Lowest %1% · Next due ~%2d")
                                            .arg(root.fmtDec(backend.repairSummary.lowestCondPct, 1))
                                            .arg(root.fmtInt(backend.repairSummary.nextDueDays))
                                    font.pixelSize: 10
                                    color: Number(backend.repairSummary.dueCount || 0) > 0 ? theme.red : theme.cyan
                                }

                                ApexButton {
                                    visible: root.prodRepTab === 1
                                    compact: true
                                    primary: Number(backend.repairSummary.dueCount || 0) > 0
                                    text: qsTr("+ DUE → 06. TRIP")
                                    onClicked: backend.addRepairsToShopping(80.0)
                                }
                            }
                        }

                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.border }

                        StackLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            currentIndex: root.prodRepTab

                            // TAB 0: Production Lines
                            Item {
                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 6
                                    spacing: 0

                                    ListView {
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        clip: true
                                        spacing: 0
                                        model: backend.productionList
                                        delegate: Rectangle {
                                            required property int index
                                            required property var modelData
                                            width: ListView.view.width
                                            height: 24
                                            color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                            RowLayout {
                                                anchors.fill: parent
                                                spacing: 8
                                                Label { Layout.preferredWidth: 64; text: modelData.planetId; font.pixelSize: 11; color: theme.cyan }
                                                Label { Layout.preferredWidth: 110; text: modelData.type; font.pixelSize: 11; elide: Text.ElideRight }
                                                Label { Layout.preferredWidth: 46; text: root.fmtInt(modelData.efficiencyPct) + "%"; font.pixelSize: 11; color: theme.accent; horizontalAlignment: Text.AlignRight }
                                                Label {
                                                    Layout.fillWidth: true
                                                    text: qsTr("%1 active / %2 queued").arg(modelData.active).arg(modelData.queued)
                                                    font.pixelSize: 11
                                                    color: modelData.idle ? theme.red : theme.foreground
                                                    horizontalAlignment: Text.AlignRight
                                                }
                                            }
                                        }
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        visible: backend.productionList.length === 0
                                        text: qsTr("No production lines synced yet.")
                                        color: theme.muted; font.pixelSize: 11
                                    }
                                }
                            }

                            // TAB 1: Automated Repair Tracker (Buildings & Ships)
                            Item {
                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 6
                                    spacing: 0

                                    RowLayout {
                                        Layout.fillWidth: true
                                        implicitHeight: 20
                                        spacing: 6
                                        SortHeader { Layout.preferredWidth: 84; text: qsTr("Asset"); sortKey: "asset"; currentKey: root.repSortKey; ascending: root.repSortAsc; defaultAsc: true; toolTip: qsTr("Building group or ship (click any row to inspect repair details)."); onToggled: function(k, a) { root.repSortKey = k; root.repSortAsc = a } }
                                        SortHeader { Layout.preferredWidth: 58; text: qsTr("Loc"); sortKey: "location"; currentKey: root.repSortKey; ascending: root.repSortAsc; defaultAsc: true; toolTip: qsTr("Planet ID or ship location."); onToggled: function(k, a) { root.repSortKey = k; root.repSortAsc = a } }
                                        SortHeader { Layout.preferredWidth: 50; text: qsTr("Cond"); sortKey: "conditionPct"; currentKey: root.repSortKey; ascending: root.repSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Current structural condition %. Optimal PrUn repair window is 75%–80%."); onToggled: function(k, a) { root.repSortKey = k; root.repSortAsc = a } }
                                        SortHeader { Layout.preferredWidth: 40; text: qsTr("Age"); sortKey: "ageDays"; currentKey: root.repSortKey; ascending: root.repSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Days since built or last repaired."); onToggled: function(k, a) { root.repSortKey = k; root.repSortAsc = a } }
                                        SortHeader { Layout.preferredWidth: 46; text: qsTr("Due In"); sortKey: "estDaysTo80"; currentKey: root.repSortKey; ascending: root.repSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Estimated days until this asset reaches 80% condition."); onToggled: function(k, a) { root.repSortKey = k; root.repSortAsc = a } }
                                        SortHeader { Layout.preferredWidth: 56; text: qsTr("Status"); sortKey: "status"; currentKey: root.repSortKey; ascending: root.repSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("REPAIR! = ≤80% condition, SOON = 80–85%, OK = >85%."); onToggled: function(k, a) { root.repSortKey = k; root.repSortAsc = a } }
                                        SortHeader { Layout.fillWidth: true; text: qsTr("Repair Mats"); toolTip: qsTr("Materials required to repair back to 100% condition.") }
                                        SortHeader { Layout.preferredWidth: 62; text: qsTr("Cost"); sortKey: "costAic"; currentKey: root.repSortKey; ascending: root.repSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("CX Ask cost of repair materials."); onToggled: function(k, a) { root.repSortKey = k; root.repSortAsc = a } }
                                        Label { Layout.preferredWidth: 24; text: ""; font.pixelSize: 10 }
                                    }
                                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                                    ListView {
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        clip: true
                                        spacing: 0
                                        model: root.sortRows(backend.repairList, root.repSortKey, root.repSortAsc)
                                        delegate: Rectangle {
                                            id: repRowItem
                                            required property int index
                                            required property var modelData
                                            width: ListView.view.width
                                            height: 24
                                            color: repRowMouse.containsMouse ? "#2d3138" : (index % 2 === 1 ? theme.rowAlt : "transparent")

                                            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                            MouseArea {
                                                id: repRowMouse
                                                anchors.fill: parent
                                                hoverEnabled: true
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: {
                                                    if (repRowItem.modelData.kind === "SHIP") {
                                                        const s = String(repRowItem.modelData.asset || "")
                                                        const m = s.match(/\(([^)]+)\)/)
                                                        backend.requestInspect("SHP", m ? m[1] : s)
                                                    } else {
                                                        const b = String(repRowItem.modelData.asset || "").split(" ")[0]
                                                        backend.requestInspect("BLD", b)
                                                    }
                                                }
                                            }

                                            RowLayout {
                                                anchors.fill: parent
                                                spacing: 6
                                                Label {
                                                    Layout.preferredWidth: 84
                                                    text: modelData.asset
                                                    font.pixelSize: 11; font.bold: true; elide: Text.ElideRight
                                                    color: modelData.kind === "SHIP" ? theme.green : theme.foreground
                                                }
                                                Label { Layout.preferredWidth: 58; text: modelData.location; font.pixelSize: 10; color: theme.cyan; elide: Text.ElideRight }
                                                Label {
                                                    Layout.preferredWidth: 50
                                                    text: root.fmtDec(modelData.conditionPct, 1) + "%"
                                                    font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                                    color: Number(modelData.conditionPct) <= 80 ? theme.red
                                                         : (Number(modelData.conditionPct) <= 85 ? theme.yellow : theme.green)
                                                }
                                                Label { Layout.preferredWidth: 40; text: root.fmtInt(modelData.ageDays) + "d"; font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                                Label {
                                                    Layout.preferredWidth: 46
                                                    text: Number(modelData.estDaysTo80) <= 0 ? qsTr("NOW") : ("~" + root.fmtInt(modelData.estDaysTo80) + "d")
                                                    font.pixelSize: 10; font.bold: Number(modelData.estDaysTo80) <= 0; horizontalAlignment: Text.AlignRight
                                                    color: Number(modelData.estDaysTo80) <= 0 ? theme.red : theme.muted
                                                }
                                                Label {
                                                    Layout.preferredWidth: 56
                                                    text: modelData.status
                                                    font.pixelSize: 9; font.bold: true; horizontalAlignment: Text.AlignHCenter
                                                    color: modelData.status === "REPAIR!" ? theme.red
                                                         : (modelData.status === "WATCH" ? theme.yellow : theme.green)
                                                }
                                                Label { Layout.fillWidth: true; text: modelData.materialsText; font.pixelSize: 10; color: theme.muted; elide: Text.ElideRight }
                                                Label {
                                                    Layout.preferredWidth: 62
                                                    text: Number(modelData.costAic || 0) > 0 ? root.fmtInt(modelData.costAic) : "0"
                                                    font.pixelSize: 10; font.bold: Number(modelData.costAic || 0) > 0; horizontalAlignment: Text.AlignRight
                                                    color: Number(modelData.costAic || 0) > 0 ? theme.accent : theme.muted
                                                }
                                                Item {
                                                    Layout.preferredWidth: 24; implicitHeight: 20
                                                    ApexButton {
                                                        anchors.centerIn: parent
                                                        visible: (modelData.materials || []).length > 0
                                                        compact: true; implicitWidth: 22; text: "+"
                                                        onClicked: backend.addRepairRowToShopping(modelData.index)
                                                    }
                                                }
                                            }
                                        }
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        visible: backend.repairList.length === 0
                                        text: qsTr("No buildings or ships synced yet. Press R to sync FIO.")
                                        color: theme.muted; font.pixelSize: 11
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // Lower Tiled Row: HAUL Calculator (Left) | LIVE STORAGE INV Grid (Right)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 240
            spacing: 4

            // HAUL Calculator
            ApexTile {
                objectName: "opsHaulTile"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 580
                cmd: "HAUL"
                title: qsTr("Haul & Fuel Calculator")
                metaText: qsTr("%1 %2 · %3% hold · Fuel %4%")
                          .arg(root.fmtInt(backend.haulSummary.totalValue))
                          .arg(backend.currencyCode)
                          .arg(root.fmtDec(backend.haulSummary.holdPct, 1))
                          .arg(root.fmtDec(backend.haulSummary.fuelPct, 1))
                metaColor: Number(backend.haulSummary.holdPct || 0) > 100 ? theme.red : theme.accent

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        ApexInput { id: haulTickerField; Layout.preferredWidth: 88; placeholderText: qsTr("Ticker") }
                        ApexInput {
                            id: haulQtyField; Layout.preferredWidth: 74; placeholderText: qsTr("Qty")
                            inputMethodHints: Qt.ImhFormattedNumbersOnly
                            onAccepted: addHaulBtn.clicked()
                        }
                        ApexButton {
                            id: addHaulBtn; primary: true; text: qsTr("ADD")
                            onClicked: {
                                const q = parseFloat(haulQtyField.text)
                                if (haulTickerField.text.trim() !== "" && !isNaN(q) && q > 0) {
                                    backend.addHaulItem(haulTickerField.text, q)
                                    haulTickerField.text = ""
                                    haulQtyField.text = ""
                                }
                            }
                        }
                        ApexButton {
                            objectName: "opsPackSurplusBtn"
                            text: qsTr("PACK SURPLUS")
                            compact: true
                            onClicked: backend.packSurplusIntoHaul()
                        }
                        ApexButton {
                            text: qsTr("+ BUY RESTOCK")
                            compact: true
                            onClicked: backend.addBurnRestockToShopping()
                        }
                        ApexButton {
                            text: qsTr("06. TRIP →")
                            compact: true
                            onClicked: root.openTripPlanner()
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: qsTr("%1 t / %2 m³ · Fuel %3")
                                  .arg(root.fmtDec(backend.haulSummary.totalWeight, 1))
                                  .arg(root.fmtDec(backend.haulSummary.totalVolume, 1))
                                  .arg(root.fmtInt(backend.haulSummary.fuelCost))
                            font.pixelSize: 10; color: theme.muted
                        }
                    }

                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 0
                        model: backend.haulItems
                        delegate: Rectangle {
                            required property int index
                            required property var modelData
                            objectName: modelData.ticker === "COF" ? "opsBurnCofRow" : ""
                            width: ListView.view.width
                            height: 42
                            color: index % 2 === 1 ? theme.rowAlt : "transparent"

                            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                            RowLayout {
                                anchors.fill: parent
                                spacing: 8
                                Item {
                                    Layout.preferredWidth: 42
                                    implicitHeight: 36
                                    TickerChip {
                                        anchors.verticalCenter: parent.verticalCenter
                                        ticker: modelData.ticker
                                        amount: Math.round(Number(modelData.qty || 0))
                                        tileSize: 36
                                    }
                                }
                                Label { Layout.preferredWidth: 64; text: "@ " + root.fmtDec(modelData.price, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.fillWidth: true; text: root.fmtInt(modelData.value) + " " + backend.currencyCode; font.pixelSize: 11; font.bold: true; color: theme.accent; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 62; text: root.fmtDec(modelData.weight, 1) + " t"; font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 68; text: root.fmtDec(modelData.volume, 1) + " m³"; font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                ApexButton { compact: true; danger: true; text: "×"; onClicked: backend.removeHaulItem(modelData.index) }
                            }
                        }
                    }
                }
            }

            // Live Storage Inventory Tile (Authentic APEX Square Item Grid!)
            ApexTile {
                objectName: "opsInvTile"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 740
                cmd: "INV"
                title: qsTr("Live Storage Inventories")
                metaText: qsTr("%1 store(s)").arg(backend.storageList.length)
                metaColor: theme.cyan

                Flickable {
                    anchors.fill: parent
                    anchors.margins: 8
                    contentWidth: width
                    contentHeight: invCol.implicitHeight
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    ColumnLayout {
                        id: invCol
                        width: parent.width
                        spacing: 10

                        Repeater {
                            model: backend.storageList
                            delegate: ColumnLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 5

                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.label
                                    font.pixelSize: 10
                                    font.bold: true
                                    color: theme.cyan
                                }

                                Flow {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Repeater {
                                        model: modelData.items || []
                                        delegate: TickerChip {
                                            required property var modelData
                                            ticker: modelData.ticker
                                            category: modelData.category || ""
                                            amount: Math.round(Number(modelData.amount || 0))
                                            tileSize: 38
                                        }
                                    }
                                }
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            visible: backend.storageList.length === 0
                            text: qsTr("No storage inventories synced yet. Press R to sync FIO.")
                            color: theme.muted; font.pixelSize: 11
                        }
                    }
                }
            }
        }
    }

    // Inline APEX Popup for local ship alias / rename
    Popup {
        id: shipRenamePopup
        property string targetReg: ""
        anchors.centerIn: Overlay.overlay
        width: 320
        height: 126
        modal: true
        focus: true
        Overlay.modal: Rectangle { color: "#aa0d0f12" }
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        padding: 0
        background: Rectangle { color: theme.surface; border.color: theme.accent; border.width: 1; radius: 0 }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.fillWidth: true; implicitHeight: 24; color: theme.header
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8
                    Label { text: qsTr("RENAME SHIP (%1)").arg(shipRenamePopup.targetReg); font.pixelSize: 10; font.bold: true; color: "#e2e8ed" }
                    Item { Layout.fillWidth: true }
                    ApexButton { compact: true; text: "×"; onClicked: shipRenamePopup.close() }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true; Layout.fillHeight: true; Layout.margins: 10; spacing: 8
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Local display name (leave blank to use in-game APEX name):")
                    font.pixelSize: 10; color: theme.muted; wrapMode: Text.Wrap
                }
                RowLayout {
                    Layout.fillWidth: true; spacing: 6
                    ApexInput {
                        id: shipRenameField
                        Layout.fillWidth: true
                        placeholderText: shipRenamePopup.targetReg
                        onAccepted: {
                            backend.setShipAlias(shipRenamePopup.targetReg, text)
                            shipRenamePopup.close()
                        }
                    }
                    ApexButton {
                        primary: true; text: qsTr("SAVE")
                        onClicked: {
                            backend.setShipAlias(shipRenamePopup.targetReg, shipRenameField.text)
                            shipRenamePopup.close()
                        }
                    }
                }
            }
        }
    }
}
