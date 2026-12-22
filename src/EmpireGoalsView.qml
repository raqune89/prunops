import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal requestEditGoal(var goalData)
    signal requestOpenAdvisor()

    property int goalsTab: 0 // 0 = Active, 1 = Completed
    property string ioSortKey: ""
    property bool ioSortAsc: false
    property string goalSortKey: ""
    property bool goalSortAsc: true

    function sortRows(list, key, asc) {
        if (!list || list.length === 0 || !key) return list || []
        const copy = list.slice()
        copy.sort(function(a, b) {
            if (key === "id") {
                const na = parseInt(String(a.id || "").replace(/\D/g, "")) || 0
                const nb = parseInt(String(b.id || "").replace(/\D/g, "")) || 0
                return asc ? (na - nb) : (nb - na)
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

    function fmtInt(v) {
        const _lang = translator.language
        return Math.round(Number(v || 0)).toLocaleString(Qt.locale(), 'f', 0)
    }

    function fmtDec(v, d) {
        const _lang = translator.language
        return Number(v || 0).toLocaleString(Qt.locale(), 'f', d)
    }

    // Full-viewport layout — zero blank bottom space
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        // Top Empire KPI Strip (50px)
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
                toolTip: qsTr("Count of plans marked 'Include in Empire Rollup' (●) in 02. PLAN.")
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Empire Net Profit / Day")
                value: root.fmtInt(backend.empireSummary.dailyNetProfit) + " " + backend.currencyCode
                subtitle: qsTr("Combined active plans")
                accentColor: Number(backend.empireSummary.dailyNetProfit || 0) >= 0 ? theme.green : theme.red
                toolTip: qsTr("Combined daily net profit across all active empire bases after inputs, workforce, and repairs.")
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Total Empire CapEx")
                value: root.fmtInt(backend.empireSummary.totalCapEx)
                subtitle: qsTr("All active bases")
                accentColor: theme.foreground
                toolTip: qsTr("Total replacement construction cost of all buildings across your active empire bases.")
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Empire ROI Payback")
                value: Number(backend.empireSummary.paybackDays || 0) > 0
                       ? qsTr("%1 d").arg(root.fmtDec(backend.empireSummary.paybackDays, 1))
                       : "—"
                subtitle: qsTr("Capital recovery")
                toolTip: qsTr("Days for Empire Net Profit/d to recover Total Empire CapEx.")
                accentColor: theme.accent
            }
        }

        // Middle Row: Empire I/O (Left) | Goals Roadmap (Right)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 460
            spacing: 4

            ApexTile {
                Layout.fillWidth: false
                Layout.minimumWidth: 320
                Layout.preferredWidth: 340
                Layout.maximumWidth: 360
                Layout.fillHeight: true
                cmd: "EMP IO"
                title: qsTr("Empire Material Balance")
                metaText: qsTr("Net / day")

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        implicitHeight: 20
                        spacing: 6
                        SortHeader { Layout.preferredWidth: 42; text: qsTr("Mat"); sortKey: "ticker"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; defaultAsc: true; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                        SortHeader { Layout.preferredWidth: 64; text: qsTr("Net/d"); sortKey: "netPerDay"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                        SortHeader { Layout.preferredWidth: 84; text: qsTr("%1/d").arg(backend.currencyCode); sortKey: "valuePerDay"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                        SortHeader { Layout.fillWidth: true; text: qsTr("Flow"); sortKey: "kind"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                    }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 0
                        model: root.sortRows(backend.empireSummary.materialIo || [], root.ioSortKey, root.ioSortAsc)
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
                                Item { Layout.preferredWidth: 42; implicitHeight: 34; TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; tileSize: 34 } }
                                Label {
                                    Layout.preferredWidth: 64
                                    text: (Number(modelData.netPerDay) >= 0 ? "+" : "") + root.fmtDec(modelData.netPerDay, 1)
                                    font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                    color: Number(modelData.netPerDay) >= 0 ? theme.green : theme.yellow
                                }
                                Label {
                                    Layout.preferredWidth: 84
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
                                ApexButton {
                                    visible: modelData.kind === "IMPORT"
                                    compact: true
                                    text: qsTr("+14d")
                                    onClicked: backend.requestShopPicker(
                                                   modelData.ticker,
                                                   Math.max(1, Math.ceil(-Number(modelData.netPerDay || 0) * 14)),
                                                   "IMPORT",
                                                   1)
                                }
                            }
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: (backend.empireSummary.materialIo || []).length === 0
                        text: qsTr("Mark one or more plans 'Include in Empire Rollup' in 02. PLAN.")
                        font.pixelSize: 11; color: theme.muted; wrapMode: Text.Wrap
                    }
                }
            }

            // Goals & Expansion Roadmap Tile (with Active / Completed sub-tabs + AUTO-ASSESS)
            Rectangle {
                objectName: "empireGoalsTile"
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: theme.surface
                border.width: 1
                border.color: theme.border

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    // Slate-blue APEX header
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 23
                        color: theme.header
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 7
                            anchors.rightMargin: 7
                            spacing: 6
                            Label { text: qsTr("GOALS & EXPANSION ROADMAP"); font.pixelSize: 10; font.bold: true; font.letterSpacing: 0.4; color: "#e2e8ed" }
                            Label { text: "GOALS"; font.pixelSize: 9; color: "#7f96a6" }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: backend.activeContractCount > 0
                                      ? qsTr("%1 contract · %2 goals · %3 completed")
                                        .arg(backend.activeContractCount)
                                        .arg(Math.max(0, backend.goalsList.length - backend.activeContractCount))
                                        .arg(backend.completedGoalsList.length)
                                      : qsTr("%1 active · %2 completed").arg(backend.goalsList.length).arg(backend.completedGoalsList.length)
                                font.pixelSize: 10; color: theme.accent
                            }
                        }
                    }

                    // APEX Sub-tab bar (Active | Completed) + AUTO-ASSESS trigger
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 26
                        color: theme.subHeader

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 12

                            Repeater {
                                model: [
                                    { idx: 0, label: qsTr("Active (%1)").arg(backend.goalsList.length) },
                                    { idx: 1, label: qsTr("Completed (%1)").arg(backend.completedGoalsList.length) }
                                ]
                                delegate: Item {
                                    id: gTab
                                    required property var modelData
                                    readonly property bool active: root.goalsTab === modelData.idx
                                    implicitHeight: 26
                                    implicitWidth: gTabLbl.implicitWidth + 4

                                    Label {
                                        id: gTabLbl
                                        anchors.centerIn: parent
                                        text: modelData.label
                                        font.pixelSize: 10; font.bold: gTab.active
                                        color: gTab.active ? "#ececec" : theme.muted
                                    }
                                    Rectangle {
                                        visible: gTab.active
                                        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                                        height: 2; color: theme.accent
                                    }
                                    MouseArea { anchors.fill: parent; onClicked: root.goalsTab = modelData.idx }
                                }
                            }

                            Item { Layout.fillWidth: true }

                            ApexButton {
                                objectName: "empireAutoAssessBtn"
                                primary: true
                                text: qsTr("AUTO-ASSESS (≤10)")
                                onClicked: {
                                    backend.autoAssessGoals(true)
                                    root.goalsTab = 0
                                }
                            }
                            ApexButton {
                                text: qsTr("SUGGEST (%1)").arg(backend.suggestedGoals.length)
                                onClicked: {
                                    backend.refreshGoalSuggestions()
                                    root.requestOpenAdvisor()
                                }
                            }
                            ApexButton {
                                visible: root.goalsTab === 0 && backend.goalsList.length > 0
                                danger: true
                                text: qsTr("CLEAR")
                                onClicked: backend.clearActiveGoals()
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    StackLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        currentIndex: root.goalsTab

                        // SUB-TAB 0: Active Goals
                        Item {
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 6
                                spacing: 4

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    ApexInput { id: gPhase; Layout.preferredWidth: 70; placeholderText: qsTr("Phase") }
                                    ApexInput { id: gTitle; Layout.fillWidth: true; placeholderText: qsTr("Add custom milestone...") }
                                    ApexSelect { id: gType; Layout.preferredWidth: 82; model: ["AIC", "AIC/d", "Area", "Bases", "Expert", "Milestone"] }
                                    ApexInput { id: gTarget; Layout.preferredWidth: 74; placeholderText: qsTr("Target"); inputMethodHints: Qt.ImhFormattedNumbersOnly }
                                    ApexButton {
                                        text: qsTr("+ ADD")
                                        onClicked: {
                                            if (gTitle.text.trim() !== "") {
                                                const t = gType.currentText
                                                const auto = (t === "AIC" || t === "AIC/d" || t === "Area" || t === "Bases")
                                                backend.addGoal(gPhase.text || "Phase 1", gTitle.text, t, parseFloat(gTarget.text) || 1, 0, auto, "")
                                                gTitle.text = ""
                                                gTarget.text = ""
                                            }
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    implicitHeight: 20
                                    spacing: 6
                                    SortHeader { Layout.preferredWidth: 58; text: qsTr("ID"); sortKey: "id"; currentKey: root.goalSortKey; ascending: root.goalSortAsc; defaultAsc: true; onToggled: function(k, a) { root.goalSortKey = k; root.goalSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 50; text: qsTr("Phase"); sortKey: "phase"; currentKey: root.goalSortKey; ascending: root.goalSortAsc; defaultAsc: true; onToggled: function(k, a) { root.goalSortKey = k; root.goalSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 255; text: qsTr("Milestone"); sortKey: "title"; currentKey: root.goalSortKey; ascending: root.goalSortAsc; defaultAsc: true; onToggled: function(k, a) { root.goalSortKey = k; root.goalSortAsc = a } }
                                    Label { Layout.fillWidth: true; text: qsTr("Notes"); font.pixelSize: 10; color: theme.muted }
                                    SortHeader { Layout.preferredWidth: 102; text: qsTr("Progress"); sortKey: "pct"; currentKey: root.goalSortKey; ascending: root.goalSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.goalSortKey = k; root.goalSortAsc = a } }
                                    Label { Layout.preferredWidth: 44; text: qsTr("ETA"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                    SortHeader { Layout.preferredWidth: 72; text: qsTr("Status"); sortKey: "status"; currentKey: root.goalSortKey; ascending: root.goalSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignHCenter; onToggled: function(k, a) { root.goalSortKey = k; root.goalSortAsc = a } }
                                    Label { Layout.preferredWidth: 104; text: qsTr("Actions"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                                ListView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    spacing: 0
                                    model: root.sortRows(backend.goalsList, root.goalSortKey, root.goalSortAsc)
                                    delegate: Rectangle {
                                        id: activeGoalRow
                                        required property int index
                                        required property var modelData
                                        readonly property bool isCont: Boolean(modelData.isContract)
                                        width: ListView.view.width
                                        height: 28
                                        color: {
                                            if (isCont) {
                                                if (Boolean(modelData.contractOverdue))
                                                    return activeGoalMouse.containsMouse ? "#3b1d22" : "#2e171b"
                                                return activeGoalMouse.containsMouse ? "#1b3342" : "#142530"
                                            }
                                            if (modelData.readyToAck)
                                                return activeGoalMouse.containsMouse ? "#243d28" : "#1d3020"
                                            return activeGoalMouse.containsMouse ? "#2d3138" : (index % 2 === 1 ? theme.rowAlt : "transparent")
                                        }

                                        // Distinct 3px left cyan/red accent bar for active in-game Contracts
                                        Rectangle {
                                            visible: activeGoalRow.isCont
                                            anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
                                            width: 3
                                            color: Boolean(activeGoalRow.modelData.contractOverdue) ? theme.red : theme.cyan
                                        }

                                        Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                        MouseArea {
                                            id: activeGoalMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                if (activeGoalRow.isCont)
                                                    backend.requestInspect("CONTD", activeGoalRow.modelData.contractId)
                                                else
                                                    backend.requestInspectGoal(activeGoalRow.modelData.index)
                                            }
                                        }

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: activeGoalRow.isCont ? 5 : 0
                                            spacing: 6
                                            Label {
                                                Layout.preferredWidth: 58
                                                text: modelData.id
                                                font.pixelSize: 10; font.bold: true; elide: Text.ElideRight
                                                color: activeGoalRow.isCont ? theme.accent : theme.cyan
                                            }
                                            Item {
                                                Layout.preferredWidth: 50
                                                implicitHeight: 18
                                                Rectangle {
                                                    visible: activeGoalRow.isCont
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    width: parent.width; height: 16
                                                    color: Boolean(activeGoalRow.modelData.contractOverdue) ? "#4a1b22" : "#103242"
                                                    border.width: 1
                                                    border.color: Boolean(activeGoalRow.modelData.contractOverdue) ? theme.red : theme.cyan
                                                    Label {
                                                        anchors.centerIn: parent
                                                        text: qsTr("CONTR")
                                                        font.pixelSize: 8; font.bold: true
                                                        color: Boolean(activeGoalRow.modelData.contractOverdue) ? theme.red : theme.cyan
                                                    }
                                                }
                                                Label {
                                                    visible: !activeGoalRow.isCont
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    width: parent.width
                                                    text: modelData.phase
                                                    font.pixelSize: 10; color: theme.muted; elide: Text.ElideRight
                                                }
                                            }
                                            Label {
                                                Layout.preferredWidth: 255
                                                text: modelData.title
                                                font.pixelSize: 11; font.bold: activeGoalRow.isCont
                                                elide: Text.ElideRight
                                                color: activeGoalRow.isCont ? "#e8f6fc"
                                                     : (modelData.readyToAck ? theme.green : theme.foreground)
                                            }
                                            Label { Layout.fillWidth: true; text: modelData.notes; font.pixelSize: 10; color: activeGoalRow.isCont ? "#96b8c9" : theme.muted; elide: Text.ElideRight }

                                            RowLayout {
                                                Layout.fillWidth: false
                                                Layout.preferredWidth: 102; Layout.minimumWidth: 102; Layout.maximumWidth: 102
                                                spacing: 4
                                                Rectangle {
                                                    Layout.fillWidth: true; implicitHeight: 8; color: "#191b1e"; border.width: 1; border.color: "#44494f"
                                                    Rectangle {
                                                        anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                                        width: Math.max(0, Math.min(1, Number(modelData.pct || 0) / 100.0)) * (parent.width - 2)
                                                        color: Number(modelData.pct || 0) >= 100 ? theme.green
                                                             : (activeGoalRow.isCont ? theme.cyan : theme.accent)
                                                    }
                                                }
                                                Label { Layout.preferredWidth: 32; text: root.fmtDec(modelData.pct, 0) + "%"; font.pixelSize: 10; horizontalAlignment: Text.AlignRight }
                                            }

                                            Label {
                                                Layout.preferredWidth: 44
                                                text: modelData.eta
                                                font.pixelSize: 10; font.bold: activeGoalRow.isCont && Boolean(modelData.contractUrgent)
                                                horizontalAlignment: Text.AlignRight
                                                color: activeGoalRow.isCont
                                                       ? (Boolean(modelData.contractOverdue) ? theme.red
                                                          : (Boolean(modelData.contractUrgent) ? theme.accent : theme.cyan))
                                                       : (modelData.eta === "Ready!" ? theme.green : theme.muted)
                                            }

                                            Item {
                                                Layout.preferredWidth: 72
                                                implicitHeight: 20
                                                ApexButton {
                                                    visible: !activeGoalRow.isCont
                                                    anchors.fill: parent
                                                    text: modelData.status
                                                    onClicked: backend.cycleGoalStatus(modelData.index)
                                                }
                                                Rectangle {
                                                    visible: activeGoalRow.isCont
                                                    anchors.fill: parent
                                                    color: Boolean(activeGoalRow.modelData.contractOverdue) ? "#4a1b22" : "#152b36"
                                                    border.width: 1
                                                    border.color: Boolean(activeGoalRow.modelData.contractOverdue) ? theme.red : "#2e6780"
                                                    Label {
                                                        anchors.centerIn: parent
                                                        text: modelData.status
                                                        font.pixelSize: 9; font.bold: true
                                                        color: Boolean(activeGoalRow.modelData.contractOverdue) ? theme.red : theme.cyan
                                                    }
                                                }
                                            }

                                            RowLayout {
                                                Layout.fillWidth: false
                                                Layout.preferredWidth: 104; Layout.minimumWidth: 104; Layout.maximumWidth: 104
                                                spacing: 3
                                                ApexButton {
                                                    visible: activeGoalRow.isCont
                                                    Layout.fillWidth: true
                                                    text: qsTr("CONTD ↗")
                                                    onClicked: backend.requestInspect("CONTD", activeGoalRow.modelData.contractId)
                                                }
                                                ApexButton {
                                                    visible: !activeGoalRow.isCont
                                                    Layout.preferredWidth: 44
                                                    primary: Boolean(modelData.readyToAck)
                                                    text: qsTr("✓ ACK")
                                                    onClicked: backend.acknowledgeGoal(modelData.index)
                                                }
                                                ApexButton {
                                                    visible: !activeGoalRow.isCont
                                                    Layout.preferredWidth: 34
                                                    text: qsTr("EDIT")
                                                    onClicked: root.requestEditGoal(modelData)
                                                }
                                                ApexButton {
                                                    visible: !activeGoalRow.isCont
                                                    compact: true; danger: true; text: "×"
                                                    onClicked: backend.deleteGoal(modelData.index)
                                                }
                                            }
                                        }
                                    }
                                }

                                Label {
                                    Layout.fillWidth: true
                                    visible: backend.goalsList.length === 0
                                    text: qsTr("No active goals. Click 'AUTO-ASSESS (≤10)' above to analyze your live game state and generate prioritized goals.")
                                    color: theme.muted; font.pixelSize: 11; wrapMode: Text.Wrap
                                }
                            }
                        }

                        // SUB-TAB 1: Completed Goals Archive
                        Item {
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 6
                                spacing: 4

                                RowLayout {
                                    Layout.fillWidth: true
                                    implicitHeight: 20
                                    spacing: 8
                                    Label { Layout.preferredWidth: 78; text: qsTr("Completed"); font.pixelSize: 10; color: theme.muted }
                                    Label { Layout.preferredWidth: 50; text: qsTr("Phase"); font.pixelSize: 10; color: theme.muted }
                                    Label { Layout.preferredWidth: 280; text: qsTr("Milestone"); font.pixelSize: 10; color: theme.muted }
                                    Label { Layout.fillWidth: true; text: qsTr("Notes"); font.pixelSize: 10; color: theme.muted }
                                    Label { Layout.preferredWidth: 88; text: qsTr("Actions"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                                ListView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    spacing: 0
                                    model: backend.completedGoalsList
                                    delegate: Rectangle {
                                        id: doneGoalRow
                                        required property int index
                                        required property var modelData
                                        readonly property bool isCont: Boolean(modelData.isContract)
                                        width: ListView.view.width
                                        height: 26
                                        color: isCont
                                               ? (doneGoalMouse.containsMouse ? "#1b3342" : "#142530")
                                               : (doneGoalMouse.containsMouse ? "#2d3138" : (index % 2 === 1 ? theme.rowAlt : "transparent"))

                                        Rectangle {
                                            visible: doneGoalRow.isCont
                                            anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
                                            width: 3
                                            color: theme.cyan
                                        }

                                        Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                        MouseArea {
                                            id: doneGoalMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                if (doneGoalRow.isCont)
                                                    backend.requestInspect("CONTD", doneGoalRow.modelData.contractId)
                                                else
                                                    backend.requestInspectGoal(doneGoalRow.modelData.index)
                                            }
                                        }

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: doneGoalRow.isCont ? 5 : 0
                                            spacing: 8
                                            Label { Layout.preferredWidth: 78; text: modelData.completedDate || "—"; font.pixelSize: 11; color: theme.green }
                                            Item {
                                                Layout.preferredWidth: 50
                                                implicitHeight: 18
                                                Rectangle {
                                                    visible: doneGoalRow.isCont
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    width: parent.width; height: 16
                                                    color: "#103242"; border.width: 1; border.color: theme.cyan
                                                    Label { anchors.centerIn: parent; text: qsTr("CONTR"); font.pixelSize: 8; font.bold: true; color: theme.cyan }
                                                }
                                                Label {
                                                    visible: !doneGoalRow.isCont
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    width: parent.width
                                                    text: modelData.phase; font.pixelSize: 10; color: theme.muted; elide: Text.ElideRight
                                                }
                                            }
                                            Label {
                                                Layout.preferredWidth: 280
                                                text: doneGoalRow.isCont ? (modelData.id + " · " + modelData.title) : modelData.title
                                                font.pixelSize: 11; font.bold: doneGoalRow.isCont
                                                color: doneGoalRow.isCont ? "#e8f6fc" : theme.foreground
                                                elide: Text.ElideRight
                                            }
                                            Label { Layout.fillWidth: true; text: modelData.notes; font.pixelSize: 10; color: doneGoalRow.isCont ? "#96b8c9" : theme.muted; elide: Text.ElideRight }
                                            RowLayout {
                                                Layout.fillWidth: false
                                                Layout.preferredWidth: 88; Layout.minimumWidth: 88; Layout.maximumWidth: 88
                                                spacing: 3
                                                ApexButton {
                                                    visible: doneGoalRow.isCont
                                                    Layout.fillWidth: true
                                                    text: qsTr("CONTD ↗")
                                                    onClicked: backend.requestInspect("CONTD", doneGoalRow.modelData.contractId)
                                                }
                                                ApexButton { visible: !doneGoalRow.isCont; Layout.fillWidth: true; text: qsTr("RESTORE"); onClicked: backend.restoreGoal(modelData.index) }
                                                ApexButton { visible: !doneGoalRow.isCont; compact: true; danger: true; text: "×"; onClicked: backend.deleteGoal(modelData.index) }
                                            }
                                        }
                                    }
                                }

                                Label {
                                    Layout.fillWidth: true
                                    visible: backend.completedGoalsList.length === 0
                                    text: qsTr("No completed goals yet. Click '✓ ACK' on any finished goal in Active to archive it here.")
                                    color: theme.muted; font.pixelSize: 11; wrapMode: Text.Wrap
                                }
                            }
                        }
                    }
                }
            }
        }

        // Bottom Tile: Daily Metrics & Growth Log (fills remaining height cleanly)
        ApexTile {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 240
            cmd: "LOG"
            title: qsTr("Daily Metrics & Growth Log")
            metaText: qsTr("%1 entries").arg(backend.metricsList.length)

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 6
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    ApexInput {
                        id: logNoteField
                        Layout.fillWidth: true
                        placeholderText: qsTr("Snapshot note (optional, e.g. Built Wave 1 expansion)...")
                        onAccepted: logSnapBtn.clicked()
                    }
                    ApexButton {
                        id: logSnapBtn
                        primary: true
                        text: qsTr("+ LOG SNAPSHOT")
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
                    Label { Layout.preferredWidth: 108; text: qsTr("Timestamp"); font.pixelSize: 10; color: theme.muted }
                    Label { Layout.preferredWidth: 84; text: qsTr("Cash"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    Label { Layout.preferredWidth: 92; text: qsTr("Liquidation"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    Label { Layout.preferredWidth: 80; text: qsTr("Net Worth Δ"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    Label { Layout.preferredWidth: 78; text: qsTr("Cashflow/d"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    Label { Layout.preferredWidth: 42; text: qsTr("Area"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    Label { Layout.preferredWidth: 42; text: qsTr("PIO"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    Label { Layout.preferredWidth: 44; text: qsTr("Sat"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                    Label { Layout.preferredWidth: 86; text: qsTr("COGC"); font.pixelSize: 10; color: theme.muted }
                    Label { Layout.fillWidth: true; text: qsTr("Notes"); font.pixelSize: 10; color: theme.muted }
                    Item { Layout.preferredWidth: 22 }
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 0
                    model: backend.metricsList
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
                            Label { Layout.preferredWidth: 108; text: modelData.date; font.pixelSize: 11; color: theme.cyan }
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
                            Label { Layout.preferredWidth: 86; text: modelData.activeCogc; font.pixelSize: 10; color: theme.muted; elide: Text.ElideRight }
                            Label { Layout.fillWidth: true; text: modelData.notes; font.pixelSize: 10; color: theme.muted; elide: Text.ElideRight }
                            ApexButton { compact: true; danger: true; text: "×"; onClicked: backend.deleteMetric(modelData.index) }
                        }
                    }
                }
            }
        }
    }
}
