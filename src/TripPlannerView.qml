import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property int subTabIndex: 0
    property alias flightPlanner: flightPlannerView

    function fmtInt(v) {
        const _lang = translator.language
        return Number(v || 0).toLocaleString(Qt.locale(), "f", 0)
    }

    function fmtDec(v, d) {
        const _lang = translator.language
        return Number(v || 0).toLocaleString(Qt.locale(), "f", d)
    }

    function verdictColor() {
        const t = backend.tripSummary.verdictTone || "muted"
        if (t === "green") return theme.green
        if (t === "yellow") return theme.yellow
        if (t === "red") return theme.red
        if (t === "cyan") return theme.cyan
        return theme.muted
    }

    function sourceColor(src) {
        if (src === "FUEL") return theme.accent
        if (src === "BURN") return theme.red
        if (src === "REPAIR") return theme.yellow
        if (src === "BUILD") return theme.cyan
        if (src === "IMPORT") return theme.yellow
        return theme.muted
    }

    function focusSearch() {
        if (subTabIndex === 0)
            shopTickerAuto.forceActiveFocus()
    }

    function fitFlightMap() {
        flightPlannerView.fitMapRoute()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        // Sub-tab switcher: CX Quick Trip (default) | Flight Planner & Galaxy Map
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 26
            color: theme.surface
            border.width: 1
            border.color: theme.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 6
                anchors.rightMargin: 6
                spacing: 4

                ApexButton {
                    objectName: "tripQuickTabBtn"
                    text: qsTr("CX QUICK TRIP")
                    compact: true
                    primary: root.subTabIndex === 0
                    onClicked: root.subTabIndex = 0
                }
                ApexButton {
                    objectName: "tripFlightTabBtn"
                    text: qsTr("FLIGHT PLANNER & MAP")
                    compact: true
                    primary: root.subTabIndex === 1
                    onClicked: {
                        root.subTabIndex = 1
                        flightPlannerView.fitMapRoute()
                    }
                }
                Item { Layout.fillWidth: true }
                ApexButton {
                    objectName: "tripOpenFlightPlannerBtn"
                    visible: root.subTabIndex === 0
                    text: qsTr("→ OPEN IN FLIGHT PLANNER")
                    compact: true
                    onClicked: {
                        backend.convertQuickTripToFlight()
                        root.subTabIndex = 1
                        flightPlannerView.fitMapRoute()
                    }
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.subTabIndex

            ColumnLayout {
                spacing: 4

        // Top KPI Row: Round-Trip Verdict, Buying Power at CX, Outbound Hold, Return Hold
        RowLayout {
            objectName: "tripTopKpis"
            Layout.fillWidth: true
            spacing: 4

            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Trip Verdict")
                value: backend.tripSummary.verdict || "EMPTY"
                subtitle: backend.tripSummary.verdictDetail || ""
                accentColor: root.verdictColor()
                toolTip: qsTr("WORTH IT (green) when round-trip fuel is ≤10% of total cargo value moved and fits within cash & ship hold.")
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Buying Power at %1").arg(backend.exchange)
                value: root.fmtInt(backend.tripSummary.cxBuyingPower) + " " + backend.currencyCode
                subtitle: qsTr("After shop: %1 %2")
                          .arg(root.fmtInt(backend.tripSummary.cashAfterShop))
                          .arg(backend.currencyCode)
                accentColor: Number(backend.tripSummary.cashAfterShop || 0) >= 0 ? theme.green : theme.red
                toolTip: qsTr("Spendable Cash + Outbound Sales Revenue = total cash available to spend on your return shopping list at the CX.")
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Outbound Sales (%1)").arg(backend.sellMode)
                value: "+" + root.fmtInt(backend.tripSummary.sellRevenue) + " " + backend.currencyCode
                subtitle: qsTr("%1t / %2m³ (%3% hold)")
                          .arg(root.fmtDec(backend.tripSummary.outWeight, 1))
                          .arg(root.fmtDec(backend.tripSummary.outVolume, 1))
                          .arg(root.fmtDec(backend.tripSummary.outHoldPct, 1))
                accentColor: Number(backend.tripSummary.outHoldPct || 0) > 100 ? theme.red : theme.accent
                toolTip: qsTr("Estimated revenue and hold usage for your Outbound Cargo (Base → CX).")
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Return Shopping (%1)").arg(backend.buyMode)
                value: "-" + root.fmtInt(backend.tripSummary.shopCost) + " " + backend.currencyCode
                subtitle: qsTr("%1t / %2m³ (%3% hold)")
                          .arg(root.fmtDec(backend.tripSummary.inWeight, 1))
                          .arg(root.fmtDec(backend.tripSummary.inVolume, 1))
                          .arg(root.fmtDec(backend.tripSummary.inHoldPct, 1))
                accentColor: Number(backend.tripSummary.inHoldPct || 0) > 100 ? theme.red : theme.cyan
                toolTip: qsTr("Estimated purchase cost and hold usage for your Return Shopping list (CX → Base).")
            }
        }

        // Compact Round-Trip Cash & Return Capacity Strip
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 26
            color: theme.surface
            border.width: 1
            border.color: theme.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 12

                Label {
                    text: qsTr("LEDGER:")
                    font.pixelSize: 10; font.bold: true; color: theme.muted
                }
                Label {
                    text: qsTr("Cash %1").arg(root.fmtInt(backend.tripSummary.startCash))
                    font.pixelSize: 10; color: theme.foreground
                }
                Label {
                    text: qsTr("+ Sell %1").arg(root.fmtInt(backend.tripSummary.sellRevenue))
                    font.pixelSize: 10; color: theme.green
                }
                Label {
                    text: qsTr("- Shop %1").arg(root.fmtInt(backend.tripSummary.shopCost))
                    font.pixelSize: 10; color: theme.cyan
                }
                Label {
                    text: qsTr("- Fuel %1 (%2%)")
                          .arg(root.fmtInt(backend.tripSummary.fuelCost))
                          .arg(root.fmtDec(backend.tripSummary.fuelPctOfTrip, 1))
                    font.pixelSize: 10; color: theme.yellow
                }
                Label {
                    text: qsTr("= Net %1 %2")
                          .arg(root.fmtInt(backend.tripSummary.netCashFlow))
                          .arg(backend.currencyCode)
                    font.pixelSize: 10; font.bold: true
                    color: Number(backend.tripSummary.netCashFlow || 0) >= 0 ? theme.green : theme.red
                }

                Item { Layout.fillWidth: true }

                Label {
                    text: qsTr("RETURN HEADROOM:")
                    font.pixelSize: 10; font.bold: true; color: theme.muted
                }
                Label {
                    text: qsTr("%1 %2 budget · %3t · %4m³ free")
                          .arg(root.fmtInt(backend.tripSummary.extraAffordable))
                          .arg(backend.currencyCode)
                          .arg(root.fmtDec(backend.tripSummary.freeWeightIn, 1))
                          .arg(root.fmtDec(backend.tripSummary.freeVolumeIn, 1))
                    font.pixelSize: 10; font.bold: true
                    color: (Number(backend.tripSummary.cashAfterShop || 0) >= 0
                            && Number(backend.tripSummary.inHoldPct || 0) <= 100) ? theme.green : theme.red
                }
            }
        }

        // Main Dual-Leg Workspace: Outbound Cargo (Left) | Return Shopping List (Right)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 4

            // LEFT TILE: Outbound Cargo (Sell to CX)
            ApexTile {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 560
                cmd: "HAUL OUT"
                title: qsTr("Outbound Cargo (Sell at %1)").arg(backend.exchange)
                metaText: qsTr("%1 item(s) · %2% hold")
                          .arg(backend.tripSummary.outCount || 0)
                          .arg(root.fmtDec(backend.tripSummary.outHoldPct, 1))
                metaColor: Number(backend.tripSummary.outHoldPct || 0) > 100 ? theme.red : theme.accent

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 4

                    // Outbound Add & Quick Actions
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        ApexAutoComplete {
                            id: outTickerAuto
                            Layout.preferredWidth: 100
                            items: backend.availableTickers
                            placeholderText: qsTr("Sell ticker...")
                        }
                        QtyStepper {
                            id: outQtyStepper
                            tight: true
                            value: 10
                            minValue: -999999
                            inputWidth: 44
                            onAccepted: function(v) {
                                if (outTickerAuto.text.trim().length > 0 && v !== 0) {
                                    backend.adjustHaulTicker(outTickerAuto.text, v)
                                    outTickerAuto.clear()
                                    outQtyStepper.setDisplayValue(10)
                                }
                            }
                        }
                        ApexButton {
                            text: outQtyStepper.value < 0 ? qsTr("− REM") : qsTr("ADD")
                            primary: outQtyStepper.value > 0
                            danger: outQtyStepper.value < 0
                            compact: true
                            enabled: outTickerAuto.text.trim().length > 0 && outQtyStepper.value !== 0
                            onClicked: {
                                backend.adjustHaulTicker(outTickerAuto.text, outQtyStepper.value)
                                outTickerAuto.clear()
                                outQtyStepper.setDisplayValue(10)
                            }
                        }
                        Item { Layout.fillWidth: true }
                        ApexButton {
                            text: qsTr("PACK SURPLUS")
                            compact: true
                            onClicked: backend.packSurplusIntoHaul()
                        }
                        ApexButton {
                            text: qsTr("CLEAR")
                            compact: true
                            onClicked: backend.clearHaul()
                        }
                    }

                    // Outbound Hold Progress Bar
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Label {
                            text: qsTr("W %1/%2t")
                                  .arg(root.fmtDec(backend.tripSummary.outWeight, 1))
                                  .arg(root.fmtInt(backend.tripSummary.shipWeightCap))
                            font.pixelSize: 10; color: theme.muted
                        }
                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 6; color: "#15171b"; border.width: 1; border.color: theme.border
                            Rectangle {
                                anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                width: Math.max(0, Math.min(1, Number(backend.tripSummary.outWeight || 0) / Math.max(1, Number(backend.tripSummary.shipWeightCap || 500)))) * (parent.width - 2)
                                color: Number(backend.tripSummary.outWeight || 0) > Number(backend.tripSummary.shipWeightCap || 500) ? theme.red : theme.accent
                            }
                        }
                        Label {
                            text: qsTr("V %1/%2m³")
                                  .arg(root.fmtDec(backend.tripSummary.outVolume, 1))
                                  .arg(root.fmtInt(backend.tripSummary.shipVolumeCap))
                            font.pixelSize: 10; color: theme.muted
                        }
                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 6; color: "#15171b"; border.width: 1; border.color: theme.border
                            Rectangle {
                                anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                width: Math.max(0, Math.min(1, Number(backend.tripSummary.outVolume || 0) / Math.max(1, Number(backend.tripSummary.shipVolumeCap || 500)))) * (parent.width - 2)
                                color: Number(backend.tripSummary.outVolume || 0) > Number(backend.tripSummary.shipVolumeCap || 500) ? theme.red : theme.cyan
                            }
                        }
                    }

                    // Header row
                    RowLayout {
                        Layout.fillWidth: true
                        implicitHeight: 18
                        spacing: 6
                        SortHeader { Layout.preferredWidth: 42; Layout.fillWidth: false; text: qsTr("Mat"); toolTip: qsTr("Commodity ticker (click any chip to inspect).") }
                        SortHeader { Layout.preferredWidth: 204; Layout.fillWidth: false; text: qsTr("Qty"); horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("Click -100/-10/-1/+1/+10/+100 or type any custom amount directly.") }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 52; text: qsTr("Unit"); horizontalAlignment: Text.AlignRight; toolTip: qsTr("Unit sell price at active Sell Mode.") }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 68; text: qsTr("Revenue"); horizontalAlignment: Text.AlignRight; toolTip: qsTr("Estimated outbound revenue for this row.") }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 72; text: qsTr("Hold"); horizontalAlignment: Text.AlignRight; toolTip: qsTr("Weight (t) and volume (m³) used in your ship's hold.") }
                        Label { Layout.preferredWidth: 22; Layout.fillWidth: false; text: ""; font.pixelSize: 10 }
                    }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 0
                        model: backend.haulItems
                        Label {
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.topMargin: 10
                            visible: backend.haulItems.length === 0
                            text: qsTr("No outbound exports loaded. Click PACK SURPLUS to load safe-to-sell base stock.")
                            color: theme.muted; font.pixelSize: 11; wrapMode: Text.Wrap
                        }
                        delegate: Rectangle {
                            required property int index
                            required property var modelData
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
                                    TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; amount: modelData.qty; tileSize: 34 }
                                }
                                QtyStepper {
                                    Layout.preferredWidth: 204
                                    Layout.fillWidth: false
                                    liveRow: true
                                    tight: true
                                    inputWidth: 42
                                    value: Math.round(Number(modelData.qty || 0))
                                    onDeltaClicked: function(d) { backend.updateHaulItem(modelData.index, Math.max(0, Number(modelData.qty) + d)) }
                                    onCustomCommitted: function(v) { backend.updateHaulItem(modelData.index, Math.max(0, v)) }
                                }
                                Label { Layout.fillWidth: true; Layout.preferredWidth: 52; text: root.fmtDec(modelData.price, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.fillWidth: true; Layout.preferredWidth: 68; text: root.fmtInt(modelData.value); font.pixelSize: 11; font.bold: true; color: theme.accent; horizontalAlignment: Text.AlignRight }
                                Label {
                                    Layout.fillWidth: true; Layout.preferredWidth: 72
                                    text: root.fmtDec(modelData.weight, 1) + "t / " + root.fmtDec(modelData.volume, 1) + "m³"
                                    font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight
                                }
                                ApexButton {
                                    Layout.preferredWidth: 22; Layout.fillWidth: false
                                    text: "×"; compact: true; danger: true
                                    onClicked: backend.removeHaulItem(modelData.index)
                                }
                            }
                        }
                    }
                }
            }

            // RIGHT TILE: Return Shopping List (Buy at CX)
            ApexTile {
                objectName: "tripRightTile"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 760
                cmd: "SHOP IN"
                title: qsTr("Return Shopping List (Buy at %1)").arg(backend.exchange)
                metaText: qsTr("%1 item(s) · %2 %3 · %4% hold")
                          .arg(backend.tripSummary.shopCount || 0)
                          .arg(root.fmtInt(backend.tripSummary.shopCost))
                          .arg(backend.currencyCode)
                          .arg(root.fmtDec(backend.tripSummary.inHoldPct, 1))
                metaColor: (Number(backend.tripSummary.cashAfterShop || 0) < 0 || Number(backend.tripSummary.inHoldPct || 0) > 100) ? theme.red : theme.cyan

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 4

                    // Row 1: Smart Fill & Affordability Fit Toolbar
                    RowLayout {
                        objectName: "tripShopToolbar"
                        Layout.fillWidth: true
                        spacing: 4
                        ApexButton {
                            text: qsTr("+ BURN RESTOCK")
                            compact: true
                            onClicked: backend.addBurnRestockToShopping()
                        }
                        ApexButton {
                            text: qsTr("+ PLAN BUILD")
                            compact: true
                            onClicked: backend.addPlanBuildToShopping()
                        }
                        ApexButton {
                            text: qsTr("+ BASE FUEL")
                            compact: true
                            onClicked: backend.addBaseFuelToShopping(200, 500)
                        }
                        ApexButton {
                            objectName: "tripAddRepairsBtn"
                            text: Number(backend.repairSummary.dueCount || 0) > 0
                                  ? qsTr("+ REPAIRS (%1)").arg(backend.repairSummary.dueCount)
                                  : qsTr("+ REPAIRS")
                            compact: true
                            onClicked: backend.addRepairsToShopping(80.0)
                        }
                        Item { Layout.fillWidth: true }
                        ApexButton {
                            text: qsTr("FIT BUDGET & HOLD")
                            primary: true
                            compact: true
                            onClicked: backend.fitShoppingToBudgetAndHold()
                        }
                        ApexButton {
                            text: qsTr("CLEAR")
                            compact: true
                            onClicked: backend.clearShoppingList()
                        }
                    }

                    // Row 2: Manual Add Bar
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        ApexAutoComplete {
                            id: shopTickerAuto
                            Layout.preferredWidth: 112
                            items: backend.availableTickers
                            placeholderText: qsTr("Buy ticker...")
                        }
                        QtyStepper {
                            id: shopQtyStepper
                            tight: true
                            value: 10
                            minValue: -999999
                            inputWidth: 46
                            onAccepted: function(v) {
                                if (shopTickerAuto.text.trim().length > 0 && v !== 0) {
                                    backend.adjustShoppingTicker(shopTickerAuto.text, v, "MANUAL", 2)
                                    shopTickerAuto.clear()
                                    shopQtyStepper.setDisplayValue(10)
                                }
                            }
                        }
                        ApexButton {
                            text: shopQtyStepper.value < 0 ? qsTr("− REMOVE") : qsTr("+ ADD TO SHOP")
                            danger: shopQtyStepper.value < 0
                            compact: true
                            enabled: shopTickerAuto.text.trim().length > 0 && shopQtyStepper.value !== 0
                            onClicked: {
                                backend.adjustShoppingTicker(shopTickerAuto.text, shopQtyStepper.value, "MANUAL", 2)
                                shopTickerAuto.clear()
                                shopQtyStepper.setDisplayValue(10)
                            }
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: qsTr("FUEL → BURN → BUILD")
                            font.pixelSize: 9; color: theme.muted
                            elide: Text.ElideRight
                        }
                    }

                    // Return Hold & Budget Utilization Bars
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Label {
                            text: qsTr("Cash %1/%2")
                                  .arg(root.fmtInt(backend.tripSummary.shopCost))
                                  .arg(root.fmtInt(backend.tripSummary.cxBuyingPower))
                            font.pixelSize: 10; color: theme.muted
                        }
                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 6; color: "#15171b"; border.width: 1; border.color: theme.border
                            Rectangle {
                                anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                width: Math.max(0, Math.min(1, Number(backend.tripSummary.shopCost || 0) / Math.max(1, Number(backend.tripSummary.cxBuyingPower || 1)))) * (parent.width - 2)
                                color: Number(backend.tripSummary.cashAfterShop || 0) < 0 ? theme.red : theme.green
                            }
                        }
                        Label {
                            text: qsTr("W %1/%2t")
                                  .arg(root.fmtDec(backend.tripSummary.inWeight, 1))
                                  .arg(root.fmtInt(backend.tripSummary.shipWeightCap))
                            font.pixelSize: 10; color: theme.muted
                        }
                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 6; color: "#15171b"; border.width: 1; border.color: theme.border
                            Rectangle {
                                anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                width: Math.max(0, Math.min(1, Number(backend.tripSummary.inWeight || 0) / Math.max(1, Number(backend.tripSummary.shipWeightCap || 500)))) * (parent.width - 2)
                                color: Number(backend.tripSummary.inWeight || 0) > Number(backend.tripSummary.shipWeightCap || 500) ? theme.red : theme.accent
                            }
                        }
                        Label {
                            text: qsTr("V %1/%2m³")
                                  .arg(root.fmtDec(backend.tripSummary.inVolume, 1))
                                  .arg(root.fmtInt(backend.tripSummary.shipVolumeCap))
                            font.pixelSize: 10; color: theme.muted
                        }
                        Rectangle {
                            Layout.fillWidth: true; implicitHeight: 6; color: "#15171b"; border.width: 1; border.color: theme.border
                            Rectangle {
                                anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                width: Math.max(0, Math.min(1, Number(backend.tripSummary.inVolume || 0) / Math.max(1, Number(backend.tripSummary.shipVolumeCap || 500)))) * (parent.width - 2)
                                color: Number(backend.tripSummary.inVolume || 0) > Number(backend.tripSummary.shipVolumeCap || 500) ? theme.red : theme.cyan
                            }
                        }
                    }

                    // Shopping List Table Header
                    RowLayout {
                        Layout.fillWidth: true
                        implicitHeight: 18
                        spacing: 6
                        SortHeader { Layout.preferredWidth: 42; Layout.fillWidth: false; text: qsTr("Mat"); toolTip: qsTr("Commodity ticker (click any chip to inspect).") }
                        SortHeader { Layout.preferredWidth: 44; Layout.fillWidth: false; text: qsTr("From"); horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("Priority source tag: FUEL (highest) → BURN → REPAIR → BUILD / MANUAL.") }
                        SortHeader { Layout.preferredWidth: 204; Layout.fillWidth: false; text: qsTr("Qty"); horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("Click -100/-10/-1/+1/+10/+100 or type any custom amount directly.") }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 48; text: qsTr("Ask"); horizontalAlignment: Text.AlignRight; toolTip: qsTr("Unit buy price at active Buy Mode.") }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 64; text: qsTr("Cost"); horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total CX cost for this row.") }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 68; text: qsTr("Hold"); horizontalAlignment: Text.AlignRight; toolTip: qsTr("Weight (t) and volume (m³) needed on the return leg.") }
                        SortHeader { Layout.fillWidth: true; Layout.preferredWidth: 74; text: qsTr("Fit"); horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("Whether this item fits within Buying Power & 500t/500m³ hold in priority order.") }
                        Label { Layout.preferredWidth: 22; Layout.fillWidth: false; text: ""; font.pixelSize: 10 }
                    }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 0
                        model: backend.shoppingItems
                        Label {
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.topMargin: 10
                            visible: backend.shoppingItems.length === 0
                            text: qsTr("Shopping list is empty. Add items here, click + BURN RESTOCK / + PLAN BUILD / + BASE FUEL, or click + SHOP from 01. OPS, 02. PLAN, 03. EMPIRE, or 05. MARKET.")
                            color: theme.muted; font.pixelSize: 11; wrapMode: Text.Wrap
                        }
                        delegate: Rectangle {
                            required property int index
                            required property var modelData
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
                                    TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; amount: modelData.qty; tileSize: 34 }
                                }
                                Label {
                                    Layout.preferredWidth: 44; Layout.fillWidth: false
                                    text: modelData.source || "MANUAL"
                                    font.pixelSize: 9; font.bold: true; horizontalAlignment: Text.AlignHCenter
                                    color: root.sourceColor(modelData.source)
                                }
                                QtyStepper {
                                    Layout.preferredWidth: 204
                                    Layout.fillWidth: false
                                    liveRow: true
                                    tight: true
                                    inputWidth: 42
                                    value: Math.round(Number(modelData.qty || 0))
                                    onDeltaClicked: function(d) { backend.adjustShoppingItemQty(modelData.index, d) }
                                    onCustomCommitted: function(v) { backend.setShoppingItemQty(modelData.index, v) }
                                }
                                Label { Layout.fillWidth: true; Layout.preferredWidth: 48; text: root.fmtDec(modelData.unitPrice, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.fillWidth: true; Layout.preferredWidth: 64; text: root.fmtInt(modelData.cost); font.pixelSize: 11; font.bold: true; color: theme.cyan; horizontalAlignment: Text.AlignRight }
                                Label {
                                    Layout.fillWidth: true; Layout.preferredWidth: 68
                                    text: root.fmtDec(modelData.weight, 1) + "t / " + root.fmtDec(modelData.volume, 1) + "m³"
                                    font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight
                                }
                                Label {
                                    Layout.fillWidth: true; Layout.preferredWidth: 74
                                    text: modelData.fitStatus === "OK"
                                          ? qsTr("OK")
                                          : (modelData.fitStatus + " (" + modelData.maxFit + ")")
                                    font.pixelSize: 9; font.bold: true; horizontalAlignment: Text.AlignHCenter
                                    color: modelData.fitStatus === "OK" ? theme.green : theme.red
                                }
                                ApexButton {
                                    Layout.preferredWidth: 22; Layout.fillWidth: false
                                    text: "×"; compact: true; danger: true
                                    onClicked: backend.removeShoppingItem(modelData.index)
                                }
                            }
                        }
                    }
                }
            }
        }
            }

            FlightPlannerView {
                id: flightPlannerView
            }
        }
    }
}
