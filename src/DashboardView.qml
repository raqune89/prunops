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

    Flickable {
        anchors.fill: parent
        anchors.margins: 4
        contentWidth: width
        contentHeight: mainCol.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: mainCol
            width: parent.width
            spacing: 4

            // Compact APEX KPI Strip (48px)
            GridLayout {
                Layout.fillWidth: true
                columns: 4
                columnSpacing: 4
                rowSpacing: 4

                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("Spendable Cash (AIC)")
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

            // Middle Row: BURN + FLT/PROD (tight 4px gutter)
            RowLayout {
                Layout.fillWidth: true
                spacing: 4

                ApexTile {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 640
                    Layout.alignment: Qt.AlignTop
                    implicitHeight: burnBody.implicitHeight + 34
                    cmd: "XIT BURN"
                    title: qsTr("Live Consumables & Restock")
                    metaText: qsTr("14d buffer")

                    ColumnLayout {
                        id: burnBody
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true
                            implicitHeight: 20
                            spacing: 6
                            Label { Layout.preferredWidth: 34; text: qsTr("Mat"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.preferredWidth: 60; text: qsTr("Stock"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 56; text: qsTr("Burn/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 54; text: qsTr("Days"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 66; text: qsTr("Status"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                            Label { Layout.preferredWidth: 60; text: qsTr("14d Buy"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.fillWidth: true; text: qsTr("Restock Cost"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        }
                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                        Repeater {
                            model: backend.burnList
                            delegate: Rectangle {
                                required property int index
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 28
                                color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 6
                                    Item {
                                        Layout.preferredWidth: 34
                                        implicitHeight: 24
                                        TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; tileSize: 24 }
                                    }
                                    Label { Layout.preferredWidth: 60; text: root.fmtInt(modelData.stock); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                    Label { Layout.preferredWidth: 56; text: root.fmtDec(modelData.dailyBurn, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                    Label { Layout.preferredWidth: 54; text: root.fmtDec(modelData.daysLeft, 1); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight }
                                    Label {
                                        Layout.preferredWidth: 66
                                        text: modelData.status
                                        font.bold: true
                                        font.pixelSize: 10
                                        horizontalAlignment: Text.AlignHCenter
                                        color: modelData.status === "RESTOCK!" ? theme.red
                                             : (modelData.status === "WATCH" ? theme.yellow : theme.green)
                                    }
                                    Label { Layout.preferredWidth: 60; text: root.fmtInt(modelData.buy14d); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                    Label { Layout.fillWidth: true; text: root.fmtInt(modelData.restockCost); font.pixelSize: 11; horizontalAlignment: Text.AlignRight; color: theme.accent }
                                }
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            Layout.topMargin: 6
                            visible: backend.burnList.length === 0
                            text: qsTr("No burn data synced yet. Press R to sync FIO.")
                            color: theme.muted
                            font.pixelSize: 11
                            wrapMode: Text.Wrap
                        }
                    }
                }

                // Right Column: FLT & PROD
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 620
                    Layout.alignment: Qt.AlignTop
                    spacing: 4

                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: fleetBody.implicitHeight + 34
                        cmd: "FLT"
                        title: qsTr("Fleet")

                        ColumnLayout {
                            id: fleetBody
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

                            Repeater {
                                model: backend.fleetList
                                delegate: Rectangle {
                                    required property int index
                                    required property var modelData
                                    Layout.fillWidth: true
                                    implicitHeight: 24
                                    color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                    RowLayout {
                                        anchors.fill: parent
                                        spacing: 6
                                        Label { Layout.preferredWidth: 78; text: modelData.name; font.pixelSize: 11; color: theme.green; elide: Text.ElideRight }

                                        // Authentic APEX dual amber (STL) / blue (FTL) fuel gauge!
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
                                            font.bold: true
                                            font.pixelSize: 10
                                            horizontalAlignment: Text.AlignHCenter
                                            color: modelData.status === "READY" ? theme.green : theme.yellow
                                        }
                                        Label { Layout.fillWidth: true; text: modelData.location; font.pixelSize: 11; elide: Text.ElideRight; color: theme.cyan }
                                    }
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                Layout.topMargin: 6
                                visible: backend.fleetList.length === 0
                                text: qsTr("No ships synced yet. Press R to sync FIO.")
                                color: theme.muted
                                font.pixelSize: 11
                            }
                        }
                    }

                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: prodBody.implicitHeight + 34
                        cmd: "PROD"
                        title: qsTr("Production Lines")

                        ColumnLayout {
                            id: prodBody
                            anchors.fill: parent
                            anchors.margins: 6
                            spacing: 0

                            Repeater {
                                model: backend.productionList
                                delegate: Rectangle {
                                    required property int index
                                    required property var modelData
                                    Layout.fillWidth: true
                                    implicitHeight: 22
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
                                Layout.topMargin: 4
                                visible: backend.productionList.length === 0
                                text: qsTr("No production lines synced yet.")
                                color: theme.muted
                                font.pixelSize: 11
                            }
                        }
                    }
                }
            }

            // Bottom Tile: HAUL Calculator
            ApexTile {
                Layout.fillWidth: true
                implicitHeight: haulBody.implicitHeight + 34
                cmd: "HAUL"
                title: qsTr("Haul & Fuel Calculator")
                metaText: qsTr("Cargo: %1 AIC | %2 t / %3 m³ (%4% hold) | Fuel: %5 AIC (%6%)")
                          .arg(root.fmtInt(backend.haulSummary.totalValue))
                          .arg(root.fmtDec(backend.haulSummary.totalWeight, 1))
                          .arg(root.fmtDec(backend.haulSummary.totalVolume, 1))
                          .arg(root.fmtDec(backend.haulSummary.holdPct, 1))
                          .arg(root.fmtInt(backend.haulSummary.fuelCost))
                          .arg(root.fmtDec(backend.haulSummary.fuelPct, 1))
                metaColor: Number(backend.haulSummary.holdPct || 0) > 100 ? theme.red : theme.accent

                ColumnLayout {
                    id: haulBody
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        ApexInput {
                            id: haulTickerField
                            Layout.preferredWidth: 96
                            placeholderText: qsTr("Ticker")
                        }
                        ApexInput {
                            id: haulQtyField
                            Layout.preferredWidth: 84
                            placeholderText: qsTr("Qty")
                            inputMethodHints: Qt.ImhFormattedNumbersOnly
                            onAccepted: addHaulBtn.clicked()
                        }
                        ApexButton {
                            id: addHaulBtn
                            primary: true
                            text: qsTr("ADD")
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
                    }

                    Repeater {
                        model: backend.haulItems
                        delegate: Rectangle {
                            required property int index
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 28
                            color: index % 2 === 1 ? theme.rowAlt : "transparent"

                            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                            RowLayout {
                                anchors.fill: parent
                                spacing: 10
                                Item {
                                    Layout.preferredWidth: 34
                                    implicitHeight: 24
                                    TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; tileSize: 24 }
                                }
                                Label { Layout.preferredWidth: 56; text: root.fmtInt(modelData.qty); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 68; text: "@ " + root.fmtDec(modelData.price, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 96; text: root.fmtInt(modelData.value) + " AIC"; font.pixelSize: 11; font.bold: true; color: theme.accent; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 64; text: root.fmtDec(modelData.weight, 1) + " t"; font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 68; text: root.fmtDec(modelData.volume, 1) + " m³"; font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Item { Layout.fillWidth: true }
                                ApexButton {
                                    compact: true
                                    danger: true
                                    text: "×"
                                    onClicked: backend.removeHaulItem(modelData.index)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
