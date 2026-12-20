import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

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
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Daily Net Profit")
                value: root.fmtInt(backend.kpis.dailyCashflow) + " /d"
                subtitle: qsTr("Active empire")
                accentColor: Number(backend.kpis.dailyCashflow || 0) >= 0 ? theme.green : theme.red
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Liquidation Value")
                value: root.fmtInt(backend.kpis.liquidationValue)
                subtitle: qsTr("Cash + Inv + CapEx")
                accentColor: theme.cyan
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Next Plan Funded")
                value: root.fmtDec(backend.kpis.waveFundedPct, 1) + "%"
                subtitle: qsTr("Goals %1/%2").arg(backend.kpis.goalsDone || 0).arg(backend.kpis.goalsTotal || 0)
                accentColor: Number(backend.kpis.waveFundedPct || 0) >= 100 ? theme.green : theme.yellow
            }
        }

        // Upper Tiled Row: BURN (Left) | FLT + PROD (Right)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 330
            spacing: 4

            ApexTile {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 680
                cmd: "XIT BURN"
                title: qsTr("Live Consumables & Restock")
                metaText: qsTr("14d buffer")

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        implicitHeight: 20
                        spacing: 8
                        Label { Layout.preferredWidth: 42; text: qsTr("Mat"); font.pixelSize: 10; color: theme.muted }
                        Label { Layout.fillWidth: true; text: qsTr("Planet"); font.pixelSize: 10; color: theme.muted }
                        Label { Layout.preferredWidth: 56; text: qsTr("Stock"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 52; text: qsTr("Burn/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 50; text: qsTr("Days"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 64; text: qsTr("Status"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                        Label { Layout.preferredWidth: 56; text: qsTr("14d Buy"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 64; text: qsTr("Ask"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 74; text: qsTr("Cost"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 0
                        model: backend.burnList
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
                                Item {
                                    Layout.preferredWidth: 42
                                    implicitHeight: 34
                                    TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; tileSize: 34 }
                                }
                                Label { Layout.fillWidth: true; text: modelData.planet; font.pixelSize: 11; color: theme.cyan; elide: Text.ElideRight }
                                Label { Layout.preferredWidth: 56; text: root.fmtInt(modelData.stock); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 52; text: root.fmtDec(modelData.dailyBurn, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 50; text: root.fmtDec(modelData.daysLeft, 1); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight }
                                Label {
                                    Layout.preferredWidth: 64
                                    text: modelData.status
                                    font.bold: true; font.pixelSize: 10; horizontalAlignment: Text.AlignHCenter
                                    color: modelData.status === "RESTOCK!" ? theme.red
                                         : (modelData.status === "WATCH" ? theme.yellow : theme.green)
                                }
                                Label { Layout.preferredWidth: 56; text: root.fmtInt(modelData.buy14d); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 64; text: root.fmtDec(modelData.ask, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 74; text: root.fmtInt(modelData.restockCost); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight; color: theme.accent }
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
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: 170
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
                            Label { Layout.preferredWidth: 78; text: qsTr("Name"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.preferredWidth: 52; text: qsTr("Fuel"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.preferredWidth: 46; text: "SF"; font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 40; text: "FF"; font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 32; text: qsTr("Jmp"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 52; text: qsTr("Status"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                            Label { Layout.fillWidth: true; text: qsTr("Location"); font.pixelSize: 10; color: theme.muted }
                        }
                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 0
                            model: backend.fleetList
                            delegate: Rectangle {
                                required property int index
                                required property var modelData
                                width: ListView.view.width
                                height: 25
                                color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 6
                                    Label { Layout.preferredWidth: 78; text: modelData.name; font.pixelSize: 11; color: theme.green; elide: Text.ElideRight }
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
                                }
                            }
                        }
                    }
                }

                ApexTile {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: 150
                    cmd: "PROD"
                    title: qsTr("Production Lines")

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
            }
        }

        // Lower Tiled Row: HAUL Calculator (Left) | LIVE STORAGE INV Grid (Right)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 370
            spacing: 4

            // HAUL Calculator
            ApexTile {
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
}
