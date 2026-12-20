import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal requestEditGoal(var goalData)
    signal requestOpenAdvisor()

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
        contentHeight: empCol.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: empCol
            width: parent.width
            spacing: 4

            // Top Empire KPI Strip
            GridLayout {
                Layout.fillWidth: true
                columns: 4
                columnSpacing: 4

                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("Active Empire Bases")
                    value: String(backend.empireSummary.activePlans || 0)
                    subtitle: qsTr("%1 total area").arg(backend.empireSummary.totalArea || 0)
                    accentColor: theme.cyan
                }
                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("Empire Net Profit / Day")
                    value: root.fmtInt(backend.empireSummary.dailyNetProfit) + " AIC"
                    subtitle: qsTr("Combined active plans")
                    accentColor: Number(backend.empireSummary.dailyNetProfit || 0) >= 0 ? theme.green : theme.red
                }
                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("Total Empire CapEx")
                    value: root.fmtInt(backend.empireSummary.totalCapEx)
                    subtitle: qsTr("All active bases")
                    accentColor: theme.foreground
                }
                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("Empire ROI Payback")
                    value: Number(backend.empireSummary.paybackDays || 0) > 0
                           ? qsTr("%1 d").arg(root.fmtDec(backend.empireSummary.paybackDays, 1))
                           : "—"
                    subtitle: qsTr("Capital recovery")
                    accentColor: theme.accent
                }
            }

            // Middle Row: Combined Empire I/O + Goals Roadmap
            RowLayout {
                Layout.fillWidth: true
                spacing: 4

                // Empire Material I/O
                ApexTile {
                    Layout.fillWidth: false
                    Layout.minimumWidth: 320
                    Layout.preferredWidth: 340
                    Layout.maximumWidth: 360
                    Layout.alignment: Qt.AlignTop
                    implicitHeight: Math.max(260, empIoBody.implicitHeight + 34)
                    cmd: "EMP IO"
                    title: qsTr("Empire Material Balance")
                    metaText: qsTr("Net / day")

                    ColumnLayout {
                        id: empIoBody
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true
                            implicitHeight: 20
                            spacing: 6
                            Label { Layout.preferredWidth: 34; text: qsTr("Mat"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.preferredWidth: 68; text: qsTr("Net/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 88; text: qsTr("AIC/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.fillWidth: true; text: qsTr("Flow"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        }
                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                        Repeater {
                            model: backend.empireSummary.materialIo || []
                            delegate: Rectangle {
                                required property int index
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 28
                                color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 6
                                    Item { Layout.preferredWidth: 34; implicitHeight: 24; TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; tileSize: 24 } }
                                    Label {
                                        Layout.preferredWidth: 68
                                        text: (Number(modelData.netPerDay) >= 0 ? "+" : "") + root.fmtDec(modelData.netPerDay, 1)
                                        font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                        color: Number(modelData.netPerDay) >= 0 ? theme.green : theme.yellow
                                    }
                                    Label {
                                        Layout.preferredWidth: 88
                                        text: root.fmtInt(modelData.valuePerDay)
                                        font.pixelSize: 11; horizontalAlignment: Text.AlignRight
                                        color: Number(modelData.valuePerDay) >= 0 ? theme.green : theme.red
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.kind
                                        font.pixelSize: 9; font.bold: true; horizontalAlignment: Text.AlignRight
                                        color: modelData.kind === "EXPORT" ? theme.green : theme.yellow
                                    }
                                }
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            visible: (backend.empireSummary.materialIo || []).length === 0
                            text: qsTr("Mark one or more plans 'Include in Empire Rollup' in 02. PLAN.")
                            font.pixelSize: 11; color: theme.muted; wrapMode: Text.Wrap
                        }
                    }
                }

                // Goals & Roadmap Tile
                ApexTile {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    implicitHeight: Math.max(260, goalsBody.implicitHeight + 34)
                    cmd: "GOALS"
                    title: qsTr("Goals & Expansion Roadmap")
                    metaText: qsTr("%1 / %2 done").arg(backend.kpis.goalsDone || 0).arg(backend.kpis.goalsTotal || 0)
                    metaColor: theme.accent

                    ColumnLayout {
                        id: goalsBody
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 4

                        // Inline Add Goal bar
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            ApexInput { id: gPhase; Layout.preferredWidth: 74; placeholderText: qsTr("Phase") }
                            ApexInput { id: gTitle; Layout.fillWidth: true; placeholderText: qsTr("New milestone title...") }
                            ApexSelect { id: gType; Layout.preferredWidth: 84; model: ["AIC", "AIC/d", "Area", "Bases", "Expert", "Milestone"] }
                            ApexInput { id: gTarget; Layout.preferredWidth: 78; placeholderText: qsTr("Target"); inputMethodHints: Qt.ImhFormattedNumbersOnly }
                            ApexButton {
                                primary: true
                                text: qsTr("+ GOAL")
                                onClicked: {
                                    if (gTitle.text.trim() !== "") {
                                        const t = gType.currentText
                                        const auto = (t === "AIC" || t === "AIC/d" || t === "Area")
                                        backend.addGoal(gPhase.text || "Phase 1", gTitle.text, t, parseFloat(gTarget.text) || 1, 0, auto, "")
                                        gTitle.text = ""
                                        gTarget.text = ""
                                    }
                                }
                            }
                            ApexButton {
                                text: qsTr("SUGGEST (%1)").arg(backend.suggestedGoals.length)
                                onClicked: {
                                    backend.refreshGoalSuggestions()
                                    root.requestOpenAdvisor()
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            implicitHeight: 20
                            spacing: 6
                            Label { Layout.preferredWidth: 28; text: qsTr("ID"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.preferredWidth: 52; text: qsTr("Phase"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.fillWidth: true; text: qsTr("Milestone"); font.pixelSize: 10; color: theme.muted }
                            Label { Layout.preferredWidth: 108; text: qsTr("Progress"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 46; text: qsTr("ETA"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                            Label { Layout.preferredWidth: 74; text: qsTr("Status"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                            Label { Layout.preferredWidth: 88; text: qsTr("Actions"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        }
                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                        Repeater {
                            model: backend.goalsList
                            delegate: Rectangle {
                                required property int index
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 26
                                color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 6
                                    Label { Layout.preferredWidth: 28; text: modelData.id; font.pixelSize: 10; font.bold: true; color: theme.cyan }
                                    Label { Layout.preferredWidth: 52; text: modelData.phase; font.pixelSize: 10; color: theme.muted }
                                    Label { Layout.fillWidth: true; text: modelData.title; font.pixelSize: 11; elide: Text.ElideRight }

                                    RowLayout {
                                        Layout.fillWidth: false
                                        Layout.preferredWidth: 108
                                        Layout.minimumWidth: 108
                                        Layout.maximumWidth: 108
                                        spacing: 4
                                        Rectangle {
                                            Layout.fillWidth: true
                                            implicitHeight: 8
                                            color: "#191b1e"
                                            border.width: 1
                                            border.color: "#44494f"
                                            Rectangle {
                                                anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                                width: Math.max(0, Math.min(1, Number(modelData.pct || 0) / 100.0)) * (parent.width - 2)
                                                color: Number(modelData.pct || 0) >= 100 ? theme.green : theme.accent
                                            }
                                        }
                                        Label {
                                            Layout.preferredWidth: 34
                                            text: root.fmtDec(modelData.pct, 0) + "%"
                                            font.pixelSize: 10; horizontalAlignment: Text.AlignRight
                                        }
                                    }

                                    Label {
                                        Layout.preferredWidth: 46
                                        text: modelData.eta
                                        font.pixelSize: 10; horizontalAlignment: Text.AlignRight
                                        color: modelData.eta === "Ready!" || modelData.eta === "Done" ? theme.green : theme.muted
                                    }

                                    ApexButton {
                                        Layout.preferredWidth: 74
                                        text: modelData.status
                                        primary: modelData.status === "Done"
                                        onClicked: backend.cycleGoalStatus(modelData.index)
                                    }

                                    RowLayout {
                                        Layout.fillWidth: false
                                        Layout.preferredWidth: 88
                                        Layout.minimumWidth: 88
                                        Layout.maximumWidth: 88
                                        spacing: 2
                                        ApexButton {
                                            compact: true
                                            visible: !modelData.autoLink
                                            text: "+"
                                            onClicked: backend.adjustGoalCurrent(modelData.index, 1)
                                        }
                                        Item { Layout.fillWidth: true; visible: Boolean(modelData.autoLink) }
                                        ApexButton {
                                            Layout.preferredWidth: 42
                                            text: qsTr("EDIT")
                                            onClicked: root.requestEditGoal(modelData)
                                        }
                                        ApexButton {
                                            compact: true
                                            danger: true
                                            text: "×"
                                            onClicked: backend.deleteGoal(modelData.index)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Bottom Tile: Daily Metrics & Growth Log
            ApexTile {
                Layout.fillWidth: true
                implicitHeight: Math.max(180, metricsBody.implicitHeight + 34)
                cmd: "LOG"
                title: qsTr("Daily Metrics & Growth Log")
                metaText: qsTr("%1 entries").arg(backend.metricsList.length)

                ColumnLayout {
                    id: metricsBody
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        ApexInput {
                            id: logNoteField
                            Layout.fillWidth: true
                            placeholderText: qsTr("Snapshot note (optional, e.g. Built Wave 1 on Harmonia)...")
                            onAccepted: logSnapBtn.clicked()
                        }
                        ApexButton {
                            id: logSnapBtn
                            primary: true
                            text: qsTr("+ LOG TODAY'S SNAPSHOT")
                            onClicked: {
                                backend.logTodaySnapshot(logNoteField.text)
                                logNoteField.text = ""
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        implicitHeight: 20
                        spacing: 8
                        Label { Layout.preferredWidth: 78; text: qsTr("Date"); font.pixelSize: 10; color: theme.muted }
                        Label { Layout.preferredWidth: 84; text: qsTr("Cash (AIC)"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 92; text: qsTr("Liquidation"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 80; text: qsTr("Net Worth Δ"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 78; text: qsTr("Cashflow/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 42; text: qsTr("Area"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 42; text: qsTr("PIO"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 44; text: qsTr("Sat"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                        Label { Layout.preferredWidth: 82; text: qsTr("COGC"); font.pixelSize: 10; color: theme.muted }
                        Label { Layout.fillWidth: true; text: qsTr("Notes"); font.pixelSize: 10; color: theme.muted }
                        Item { Layout.preferredWidth: 22 }
                    }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    Repeater {
                        model: backend.metricsList
                        delegate: Rectangle {
                            required property int index
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 23
                            color: index % 2 === 1 ? theme.rowAlt : "transparent"

                            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                            RowLayout {
                                anchors.fill: parent
                                spacing: 8
                                Label { Layout.preferredWidth: 78; text: modelData.date; font.pixelSize: 11; color: theme.cyan }
                                Label { Layout.preferredWidth: 84; text: root.fmtInt(modelData.spendableAic); font.pixelSize: 11; color: theme.accent; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 92; text: root.fmtInt(modelData.liquidationValue); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight }
                                Label {
                                    Layout.preferredWidth: 80
                                    text: (Number(modelData.delta) > 0 ? "+" : "") + root.fmtInt(modelData.delta)
                                    font.pixelSize: 11; horizontalAlignment: Text.AlignRight
                                    color: Number(modelData.delta) > 0 ? theme.green : (Number(modelData.delta) < 0 ? theme.red : theme.muted)
                                }
                                Label { Layout.preferredWidth: 78; text: root.fmtInt(modelData.dailyCashflow); font.pixelSize: 11; color: theme.green; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 42; text: String(modelData.areaUsed); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 42; text: String(modelData.pioneers); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 44; text: root.fmtDec(modelData.satisfactionPct, 0) + "%"; font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 82; text: modelData.activeCogc; font.pixelSize: 10; color: theme.muted; elide: Text.ElideRight }
                                Label { Layout.fillWidth: true; text: modelData.notes; font.pixelSize: 10; color: theme.muted; elide: Text.ElideRight }
                                ApexButton { compact: true; danger: true; text: "×"; onClicked: backend.deleteMetric(modelData.index) }
                            }
                        }
                    }
                }
            }
        }
    }
}
