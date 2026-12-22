import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal requestNewPlan()

    property int subTab: 0
    property string bldSortKey: ""
    property bool bldSortAsc: false
    property string ioSortKey: ""
    property bool ioSortAsc: false
    property string shopSortKey: ""
    property bool shopSortAsc: false
    property string cmpSortKey: ""
    property bool cmpSortAsc: false

    function sortRows(list, key, asc) {
        if (!list || list.length === 0 || !key) return list || []
        const copy = list.slice()
        copy.sort(function(a, b) {
            if (key === "paybackDays" || key === "marginalPayback") {
                const pa = Number(a[key] || 0) > 0 ? Number(a[key]) : 999999
                const pb = Number(b[key] || 0) > 0 ? Number(b[key]) : 999999
                return asc ? (pa - pb) : (pb - pa)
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

    function workforceSummaryText() {
        const wf = backend.activeSimulation.workforce || []
        if (wf.length === 0) return qsTr("None")
        const parts = []
        for (let i = 0; i < wf.length; ++i) {
            const w = wf[i]
            parts.push(w.required + "/" + w.capacity + " " + w.code)
        }
        return parts.join(" · ")
    }

    function workforceSatText() {
        const wf = backend.activeSimulation.workforce || []
        if (wf.length === 0) return qsTr("Burn -%1/d").arg(root.fmtInt(backend.activeSimulation.dailyWorkforceCost))
        return Math.round(wf[0].satisfactionPct) + "% · -" + root.fmtInt(backend.activeSimulation.dailyWorkforceCost) + "/d"
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        // LEFT PANE: PLANS + ENV/MODS (locked 244px compact APEX column)
        ColumnLayout {
            Layout.fillWidth: false
            Layout.minimumWidth: 244
            Layout.preferredWidth: 244
            Layout.maximumWidth: 244
            Layout.fillHeight: true
            spacing: 4

            // Base Plans Tile
            ApexTile {
                objectName: "planPlansTile"
                Layout.fillWidth: true
                Layout.preferredHeight: 196
                cmd: "PLAN"
                title: qsTr("Base Plans")
                metaText: String(backend.plansList.length)

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 4

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 1
                        model: backend.plansList
                        Label {
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 4
                            visible: backend.plansList.length === 0
                            text: qsTr("No plans yet. Connect FIO & click SYNC BASES, click + NEW, or open TOUR.")
                            font.pixelSize: 10; color: theme.muted; wrapMode: Text.Wrap
                        }
                        delegate: Rectangle {
                            id: planItem
                            required property int index
                            required property var modelData
                            objectName: index === 1 ? "planWave2Row" : ""
                            readonly property bool selected: index === backend.selectedPlanIndex
                            width: ListView.view.width
                            height: 36
                            color: selected ? "#332a17" : (index % 2 === 1 ? theme.rowAlt : "transparent")
                            border.width: selected ? 1 : 0
                            border.color: theme.accent

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 4
                                spacing: 0
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        Layout.fillWidth: true
                                        text: (modelData.activeInEmpire ? "● " : "") + modelData.name
                                        font.bold: planItem.selected
                                        font.pixelSize: 11
                                        color: planItem.selected ? theme.accent : theme.foreground
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: root.fmtInt(modelData.dailyNetProfit)
                                        font.pixelSize: 10
                                        font.bold: true
                                        color: Number(modelData.dailyNetProfit) >= 0 ? theme.green : theme.red
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.planetName + " (" + modelData.planetId + ") · " + modelData.areaUsed + "/" + modelData.areaLimit
                                    font.pixelSize: 9
                                    color: theme.muted
                                    elide: Text.ElideRight
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: backend.selectedPlanIndex = index
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 3
                        ApexButton { Layout.fillWidth: true; primary: true; text: qsTr("+ NEW"); onClicked: root.requestNewPlan() }
                        ApexButton { Layout.fillWidth: true; text: qsTr("CLONE"); onClicked: backend.cloneSelectedPlan() }
                        ApexButton { Layout.fillWidth: true; text: qsTr("SYNC BASES"); onClicked: backend.importAllLiveBases() }
                        ApexButton { compact: true; danger: true; text: "×"; enabled: backend.plansList.length > 1; onClicked: backend.deleteSelectedPlan() }
                    }
                }
            }

            // Planet & Modifiers Tile
            ApexTile {
                Layout.fillWidth: true
                Layout.fillHeight: true
                cmd: "ENV"
                title: qsTr("Planet & Modifiers")
                metaText: backend.activeSimulation.planetId || ""
                metaColor: theme.cyan

                Flickable {
                    anchors.fill: parent
                    anchors.margins: 6
                    contentWidth: width
                    contentHeight: modCol.implicitHeight
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    ColumnLayout {
                        id: modCol
                        width: parent.width
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            ApexInput {
                                id: planNameField
                                Layout.fillWidth: true
                                text: backend.activePlan.name || ""
                                placeholderText: qsTr("Plan name...")
                                onAccepted: backend.renameSelectedPlan(text)
                            }
                            ApexButton {
                                compact: true
                                text: qsTr("RENAME")
                                onClicked: backend.renameSelectedPlan(planNameField.text)
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            text: (backend.activeSimulation.planetName || "") + " · "
                                  + qsTr("Fertility %1%").arg(root.fmtDec(backend.activeSimulation.fertilityPct, 1))
                            font.pixelSize: 11
                            font.underline: planPlanetMouse.containsMouse
                            color: theme.cyan
                            wrapMode: Text.Wrap
                            MouseArea {
                                id: planPlanetMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: if (backend.activeSimulation.planetId) backend.requestInspect("PLI", backend.activeSimulation.planetId)
                            }
                        }

                        CheckBox {
                            Layout.fillWidth: true
                            implicitHeight: 24
                            text: qsTr("Include in Empire Rollup")
                            font.pixelSize: 10
                            checked: Boolean(backend.activePlan.activeInEmpire)
                            onToggled: {
                                const p = backend.activePlan
                                backend.setPlanMeta(p.name, p.planetId, p.areaLimit, checked, p.cogcProgram, p.corpBonusPct, p.notes)
                            }
                        }

                        Label { text: qsTr("COGC Program"); font.pixelSize: 10; color: theme.muted }
                        ApexSelect {
                            Layout.fillWidth: true
                            model: backend.cogcOptions
                            currentIndex: Math.max(0, backend.cogcOptions.indexOf(backend.activePlan.cogcProgram || "AUTO"))
                            onActivated: {
                                const p = backend.activePlan
                                backend.setPlanMeta(p.name, p.planetId, p.areaLimit, p.activeInEmpire, currentText, p.corpBonusPct, p.notes)
                            }
                        }

                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider; Layout.topMargin: 2 }

                        Label { text: qsTr("Workforce Luxuries"); font.pixelSize: 10; font.bold: true; color: theme.muted }
                        Repeater {
                            model: [
                                { tier: 0, code: "PIO", l1: "PWO", l2: "COF" },
                                { tier: 1, code: "SET", l1: "REP", l2: "KOM" },
                                { tier: 2, code: "TECH", l1: "SC", l2: "ALE" }
                            ]
                            delegate: RowLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 2
                                Label { Layout.preferredWidth: 34; text: modelData.code; font.pixelSize: 10; font.bold: true; color: theme.accent }
                                CheckBox {
                                    implicitHeight: 22
                                    text: modelData.l1
                                    font.pixelSize: 10
                                    checked: {
                                        const arr = backend.activePlan.luxuries || []
                                        return arr[modelData.tier] ? Boolean(arr[modelData.tier].lux1) : true
                                    }
                                    onToggled: backend.setPlanLuxury(modelData.tier, 0, checked)
                                }
                                CheckBox {
                                    implicitHeight: 22
                                    text: modelData.l2
                                    font.pixelSize: 10
                                    checked: {
                                        const arr = backend.activePlan.luxuries || []
                                        return arr[modelData.tier] ? Boolean(arr[modelData.tier].lux2) : true
                                    }
                                    onToggled: backend.setPlanLuxury(modelData.tier, 1, checked)
                                }
                            }
                        }

                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider; Layout.topMargin: 2 }

                        Label { text: qsTr("Experts (0–5)"); font.pixelSize: 10; font.bold: true; color: theme.muted }
                        Repeater {
                            model: ["AGRICULTURE", "FOOD_INDUSTRIES", "RESOURCE_EXTRACTION", "MANUFACTURING", "CONSTRUCTION", "CHEMISTRY", "METALLURGY"]
                            delegate: RowLayout {
                                required property string modelData
                                Layout.fillWidth: true
                                spacing: 3
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.replace("_", " ")
                                    font.pixelSize: 10
                                    elide: Text.ElideRight
                                }
                                ApexButton {
                                    compact: true
                                    text: "-"
                                    onClicked: {
                                        const cur = (backend.activePlan.experts && backend.activePlan.experts[modelData]) || 0
                                        backend.setPlanExpert(modelData, cur - 1)
                                    }
                                }
                                Label {
                                    Layout.preferredWidth: 16
                                    horizontalAlignment: Text.AlignHCenter
                                    font.bold: true
                                    font.pixelSize: 11
                                    color: theme.accent
                                    text: String((backend.activePlan.experts && backend.activePlan.experts[modelData]) || 0)
                                }
                                ApexButton {
                                    compact: true
                                    text: "+"
                                    onClicked: {
                                        const cur = (backend.activePlan.experts && backend.activePlan.experts[modelData]) || 0
                                        backend.setPlanExpert(modelData, cur + 1)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // RIGHT PANE: Compact KPI Strip + APEX Buffer Tabs
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 4

            GridLayout {
                Layout.fillWidth: true
                columns: 5
                columnSpacing: 4

                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("Net Profit / Day")
                    value: root.fmtInt(backend.activeSimulation.dailyNetProfit) + " AIC"
                    subtitle: qsTr("%1/A").arg(root.fmtDec(backend.activeSimulation.profitPerArea, 1))
                    accentColor: Number(backend.activeSimulation.dailyNetProfit || 0) >= 0 ? theme.green : theme.red
                }
                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("Area Used")
                    value: (backend.activeSimulation.areaUsed || 0) + " / " + (backend.activeSimulation.areaLimit || 500)
                    subtitle: backend.activeSimulation.activeCogc || "None"
                    accentColor: (backend.activeSimulation.areaUsed || 0) > (backend.activeSimulation.areaLimit || 500) ? theme.red : theme.accent
                }
                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("Workforce")
                    value: root.workforceSummaryText()
                    subtitle: root.workforceSatText()
                    accentColor: theme.cyan
                }
                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("Total CapEx")
                    value: root.fmtInt(backend.activeSimulation.totalCapEx)
                    subtitle: qsTr("Rep -%1/d").arg(root.fmtInt(backend.activeSimulation.dailyDegradationCost))
                    accentColor: theme.foreground
                }
                KpiCard {
                    Layout.fillWidth: true
                    title: qsTr("ROI Payback")
                    value: Number(backend.activeSimulation.paybackDays || 0) > 0
                           ? qsTr("%1 d").arg(root.fmtDec(backend.activeSimulation.paybackDays, 1))
                           : "—"
                    subtitle: qsTr("Buy %1").arg(root.fmtInt(backend.activeSimulation.shoppingTotalCost))
                    accentColor: theme.accent
                }
            }

            // APEX Slate-Blue Headered Multi-Tab Buffer
            Rectangle {
                objectName: "planSimTile"
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: theme.surface
                border.width: 1
                border.color: theme.border

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    // #26343e Slate-blue APEX buffer header
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 24
                        color: theme.header

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 7
                            anchors.rightMargin: 7
                            spacing: 6
                            Label {
                                text: qsTr("BASE SIMULATOR")
                                font.pixelSize: 10
                                font.bold: true
                                font.letterSpacing: 0.4
                                color: "#e2e8ed"
                            }
                            Label {
                                text: "SIM"
                                font.pixelSize: 9
                                color: "#7f96a6"
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: (backend.activePlan.name || "") + " · " + (backend.activeSimulation.planetId || "")
                                font.pixelSize: 10
                                color: theme.cyan
                            }
                        }
                    }

                    // APEX sub-tab bar (exact INV style underline tabs!)
                    Rectangle {
                        objectName: "planSubTabBar"
                        Layout.fillWidth: true
                        implicitHeight: 24
                        color: theme.subHeader

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 6
                            anchors.rightMargin: 6
                            spacing: 12

                            Repeater {
                                model: [
                                    { idx: 0, label: qsTr("Buildings / Recipes") },
                                    { idx: 1, label: qsTr("Material I/O") },
                                    { idx: 2, label: qsTr("Shopping List") },
                                    { idx: 3, label: qsTr("Compare Plans") }
                                ]
                                delegate: Item {
                                    id: subTabItem
                                    required property var modelData
                                    objectName: modelData.idx === 2 ? "planShoppingTabBtn" : ""
                                    readonly property bool active: root.subTab === modelData.idx
                                    implicitHeight: 24
                                    implicitWidth: subLbl.implicitWidth + 4

                                    Label {
                                        id: subLbl
                                        anchors.centerIn: parent
                                        text: modelData.label
                                        font.pixelSize: 10
                                        font.bold: subTabItem.active
                                        color: subTabItem.active ? "#ececec" : theme.muted
                                    }

                                    Rectangle {
                                        visible: subTabItem.active
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.bottom: parent.bottom
                                        height: 2
                                        color: theme.accent
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: root.subTab = modelData.idx
                                    }
                                }
                            }
                            Item { Layout.fillWidth: true }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    StackLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        currentIndex: root.subTab

                        // TAB 0: Buildings / Recipes (fills 100% of pane height, zero dead zones)
                        Item {
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 6

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 6
                                    Label { text: qsTr("Add building:"); font.pixelSize: 10; color: theme.muted }
                                    ApexAutoComplete {
                                        id: addBldAuto
                                        Layout.preferredWidth: 220
                                        items: backend.availableBuildings
                                        placeholderText: qsTr("Type bld (FRM, FP, HB2)...")
                                        allowClear: false
                                        onPicked: function(ticker) {
                                            if (ticker.length > 0) backend.adjustPlanBuildingCount(ticker, 1)
                                        }
                                    }
                                    ApexButton {
                                        primary: true
                                        text: qsTr("+ ADD")
                                        onClicked: {
                                            if (addBldAuto.selectedValue.length > 0)
                                                backend.adjustPlanBuildingCount(addBldAuto.selectedValue, 1)
                                        }
                                    }
                                    Item { Layout.fillWidth: true }
                                }

                                // Full-width Buildings table (with Workforce & Payback columns — no horizontal void!)
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8
                                    SortHeader { Layout.preferredWidth: 42; text: qsTr("Bld"); sortKey: "ticker"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; defaultAsc: true; toolTip: qsTr("Building ticker (click any chip to open its BLD Inspector buffer)."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 74; text: qsTr("Count"); sortKey: "count"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("Number of buildings of this type in the simulated plan."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 40; text: qsTr("Area"); sortKey: "area"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total plot area consumed (out of 500 Area per planet)."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 78; text: qsTr("Workforce"); horizontalAlignment: Text.AlignRight; toolTip: qsTr("Workers required by this building group (PIO/SET/TECH/ENG/SCI).") }
                                    SortHeader { Layout.preferredWidth: 46; text: qsTr("Eff %"); sortKey: "efficiencyPct"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Effective production speed including fertility, CoGC, experts, luxuries, and corp bonus."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 74; text: qsTr("Rev/d"); sortKey: "revenuePerDay"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Gross daily output value priced at your Sell Mode."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 72; text: qsTr("Inputs/d"); sortKey: "inputCostPerDay"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Daily raw material input cost priced at your Buy Mode."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 64; text: qsTr("Repair/d"); sortKey: "degradationPerDay"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Amortized daily building repair cost (over a 180-day full degradation cycle)."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 78; text: qsTr("Net/d"); sortKey: "netProfitPerDay"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Daily net profit (Rev/d − Inputs/d − Repair/d)."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 64; text: qsTr("ROI"); sortKey: "paybackDays"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Days for this building group's Net/d to pay back its construction CapEx."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                    SortHeader { Layout.fillWidth: true; Layout.minimumWidth: 72; text: qsTr("CapEx"); sortKey: "capEx"; currentKey: root.bldSortKey; ascending: root.bldSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total construction cost including prefabs and planet environmental materials."); onToggled: function(k, a) { root.bldSortKey = k; root.bldSortAsc = a } }
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                                ListView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.preferredHeight: 190
                                    clip: true
                                    spacing: 0
                                    model: root.sortRows(backend.activeSimulation.buildings || [], root.bldSortKey, root.bldSortAsc)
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
                                                TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; category: "building"; tileSize: 34 }
                                            }
                                            RowLayout {
                                                Layout.fillWidth: false
                                                Layout.minimumWidth: 74; Layout.preferredWidth: 74; Layout.maximumWidth: 74
                                                spacing: 3
                                                ApexButton { compact: true; text: "-"; onClicked: backend.adjustPlanBuildingCount(modelData.ticker, -1) }
                                                Label { Layout.fillWidth: true; text: String(modelData.count); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                                                ApexButton { compact: true; text: "+"; onClicked: backend.adjustPlanBuildingCount(modelData.ticker, 1) }
                                            }
                                            Label { Layout.preferredWidth: 40; text: String(modelData.area); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 78; text: modelData.workforce || "—"; font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 46; text: root.fmtDec(modelData.efficiencyPct, 0) + "%"; font.pixelSize: 11; color: theme.cyan; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 74; text: root.fmtInt(modelData.revenuePerDay); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 72; text: root.fmtInt(modelData.inputCostPerDay); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 64; text: root.fmtInt(modelData.degradationPerDay); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label {
                                                Layout.preferredWidth: 78
                                                text: root.fmtInt(modelData.netProfitPerDay)
                                                font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                                color: Number(modelData.netProfitPerDay) >= 0 ? theme.green : theme.red
                                            }
                                            Label {
                                                Layout.preferredWidth: 64
                                                text: Number(modelData.paybackDays || 0) > 0 ? qsTr("%1 d").arg(root.fmtDec(modelData.paybackDays, 1)) : "—"
                                                font.pixelSize: 10; color: theme.accent; horizontalAlignment: Text.AlignRight
                                            }
                                            Label { Layout.fillWidth: true; Layout.minimumWidth: 72; text: root.fmtInt(modelData.capEx); font.pixelSize: 11; horizontalAlignment: Text.AlignRight; color: theme.muted }
                                        }
                                    }
                                }

                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.border }

                                // Bottom Split: Active Recipe Mix (Left) | Quick Net I/O Balance (Right)
                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.preferredHeight: 260
                                    spacing: 10

                                    // Left: Active Recipe Mix with 36x36 square PrUn recipe tiles
                                    ColumnLayout {
                                        objectName: "planRecipeSection"
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        Layout.preferredWidth: 640
                                        spacing: 6

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 6
                                            Label { text: qsTr("Active Recipe Mix"); font.bold: true; font.pixelSize: 11; color: theme.accent }
                                            CheckBox {
                                                implicitHeight: 20
                                                text: qsTr("Auto-sync")
                                                font.pixelSize: 10
                                                checked: Boolean(backend.activePlan.syncLiveRecipes)
                                                onToggled: backend.setPlanSyncLiveRecipes(checked)
                                            }
                                            ApexButton {
                                                compact: true
                                                text: qsTr("SYNC LIVE")
                                                onClicked: backend.syncActivePlanRecipesFromLive()
                                            }
                                            Item { Layout.fillWidth: true }
                                            ApexSelect {
                                                id: recBldBox
                                                Layout.preferredWidth: 78
                                                model: {
                                                    const blds = backend.activeSimulation.buildings || []
                                                    const out = []
                                                    for (let i = 0; i < blds.length; ++i) out.push(blds[i].ticker)
                                                    return out
                                                }
                                            }
                                            ApexSelect {
                                                id: recPickBox
                                                Layout.preferredWidth: 230
                                                model: recBldBox.currentText ? backend.recipesForBuilding(recBldBox.currentText) : []
                                                textRole: "name"
                                            }
                                            ApexButton {
                                                text: qsTr("+ RECIPE")
                                                onClicked: {
                                                    const list = recPickBox.model || []
                                                    if (recPickBox.currentIndex >= 0 && recPickBox.currentIndex < list.length) {
                                                        backend.addPlanRecipe(recBldBox.currentText, list[recPickBox.currentIndex].id, 1.0)
                                                    }
                                                }
                                            }
                                        }

                                        ListView {
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            clip: true
                                            spacing: 0
                                            model: backend.activePlanRecipes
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
                                                        TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.buildingTicker; category: "building"; tileSize: 36 }
                                                    }
                                                    RecipeChips {
                                                        visible: (modelData.outputs || []).length > 0
                                                        inputs: modelData.inputs || []
                                                        outputs: modelData.outputs || []
                                                        tileSize: 36
                                                    }
                                                    Label {
                                                        Layout.fillWidth: true
                                                        text: (modelData.outputs || []).length > 0 ? "" : modelData.recipeId
                                                        font.pixelSize: 11; color: theme.muted; elide: Text.ElideRight
                                                    }
                                                    Label { text: qsTr("W:%1").arg(root.fmtDec(modelData.share, 1)); font.pixelSize: 10; color: theme.cyan }
                                                    ApexButton { compact: true; text: "-"; onClicked: backend.updatePlanRecipeShare(modelData.index, Math.max(0.5, modelData.share - 0.5)) }
                                                    ApexButton { compact: true; text: "+"; onClicked: backend.updatePlanRecipeShare(modelData.index, modelData.share + 0.5) }
                                                    ApexButton { compact: true; danger: true; text: "×"; onClicked: backend.removePlanRecipe(modelData.index) }
                                                }
                                            }
                                        }
                                    }

                                    Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: theme.divider }

                                    // Right: Live Net I/O Balance Snapshot (no wasted empty space!)
                                    ColumnLayout {
                                        Layout.fillWidth: false
                                        Layout.minimumWidth: 270
                                        Layout.preferredWidth: 290
                                        Layout.maximumWidth: 310
                                        Layout.fillHeight: true
                                        spacing: 4

                                        RowLayout {
                                            Layout.fillWidth: true
                                            Label { text: qsTr("Net Daily I/O"); font.bold: true; font.pixelSize: 11; color: theme.cyan }
                                            Item { Layout.fillWidth: true }
                                            Label {
                                                text: qsTr("%1t out · %2t in")
                                                      .arg(root.fmtDec(backend.activeSimulation.exportWeightPerDay, 0))
                                                      .arg(root.fmtDec(backend.activeSimulation.importWeightPerDay, 0))
                                                font.pixelSize: 10; color: theme.muted
                                            }
                                        }

                                        ListView {
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            clip: true
                                            spacing: 0
                                            model: backend.activeSimulation.materialIo || []
                                            delegate: Rectangle {
                                                required property int index
                                                required property var modelData
                                                width: ListView.view.width
                                                height: 36
                                                color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                                RowLayout {
                                                    anchors.fill: parent
                                                    spacing: 6
                                                    Item { Layout.preferredWidth: 36; implicitHeight: 32; TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; tileSize: 32 } }
                                                    Label {
                                                        Layout.preferredWidth: 64
                                                        text: (Number(modelData.net) >= 0 ? "+" : "") + root.fmtDec(modelData.net, 1) + "/d"
                                                        font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                                        color: Number(modelData.net) >= 0 ? theme.green : theme.yellow
                                                    }
                                                    Label {
                                                        Layout.fillWidth: true
                                                        text: root.fmtInt(modelData.netValue) + " " + backend.currencyCode
                                                        font.pixelSize: 11; horizontalAlignment: Text.AlignRight
                                                        color: Number(modelData.netValue) >= 0 ? theme.green : theme.red
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // TAB 1: Material I/O Balance
                        Item {
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 4

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 14
                                    Label {
                                        text: qsTr("Exports: %1 t/d · %2 m³/d")
                                              .arg(root.fmtDec(backend.activeSimulation.exportWeightPerDay, 1))
                                              .arg(root.fmtDec(backend.activeSimulation.exportVolumePerDay, 1))
                                        font.pixelSize: 11; color: theme.green; font.bold: true
                                    }
                                    Label {
                                        text: qsTr("Imports: %1 t/d · %2 m³/d")
                                              .arg(root.fmtDec(backend.activeSimulation.importWeightPerDay, 1))
                                              .arg(root.fmtDec(backend.activeSimulation.importVolumePerDay, 1))
                                        font.pixelSize: 11; color: theme.yellow; font.bold: true
                                    }
                                    Item { Layout.fillWidth: true }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8
                                    SortHeader { Layout.preferredWidth: 42; text: qsTr("Mat"); sortKey: "ticker"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; defaultAsc: true; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 74; text: qsTr("Prod/d"); sortKey: "produced"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 74; text: qsTr("Cons/d"); sortKey: "consumed"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 68; text: qsTr("Burn/d"); sortKey: "burn"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 80; text: qsTr("Net/d"); sortKey: "net"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 96; text: qsTr("Net AIC/d"); sortKey: "netValue"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 74; text: qsTr("Weight/d"); sortKey: "weight"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                                    SortHeader { Layout.fillWidth: true; text: qsTr("Flow"); sortKey: "kind"; currentKey: root.ioSortKey; ascending: root.ioSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.ioSortKey = k; root.ioSortAsc = a } }
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                                ListView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    spacing: 0
                                    model: root.sortRows(backend.activeSimulation.materialIo || [], root.ioSortKey, root.ioSortAsc)
                                    delegate: Rectangle {
                                        required property int index
                                        required property var modelData
                                        width: ListView.view.width
                                        height: 40
                                        color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                        RowLayout {
                                            anchors.fill: parent
                                            spacing: 8
                                            Item { Layout.preferredWidth: 42; implicitHeight: 34; TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; tileSize: 34 } }
                                            Label { Layout.preferredWidth: 74; text: root.fmtDec(modelData.produced, 1); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 74; text: root.fmtDec(modelData.consumed, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 68; text: root.fmtDec(modelData.burn, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label {
                                                Layout.preferredWidth: 80
                                                text: (Number(modelData.net) >= 0 ? "+" : "") + root.fmtDec(modelData.net, 1)
                                                font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                                color: Number(modelData.net) >= 0 ? theme.green : theme.yellow
                                            }
                                            Label {
                                                Layout.preferredWidth: 96
                                                text: root.fmtInt(modelData.netValue)
                                                font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                                color: Number(modelData.netValue) >= 0 ? theme.green : theme.red
                                            }
                                            Label { Layout.preferredWidth: 74; text: root.fmtDec(modelData.weight, 1) + " t"; font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label {
                                                Layout.fillWidth: true
                                                text: modelData.kind
                                                font.pixelSize: 10; font.bold: true; horizontalAlignment: Text.AlignRight
                                                color: modelData.kind === "EXPORT" ? theme.green : (modelData.kind === "IMPORT" ? theme.yellow : theme.muted)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // TAB 2: Net Shopping List
                        Item {
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 4

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10
                                    CheckBox { implicitHeight: 22; text: qsTr("Diff vs Live Base"); font.pixelSize: 10; checked: backend.diffAgainstLiveBase; onToggled: backend.diffAgainstLiveBase = checked }
                                    CheckBox { implicitHeight: 22; text: qsTr("Subtract Owned Inventory"); font.pixelSize: 10; checked: backend.subtractInventory; onToggled: backend.subtractInventory = checked }
                                    Item { Layout.fillWidth: true }
                                    Label {
                                        text: qsTr("To buy: %1 AIC · %2 t / %3 m³ (%4 loads)")
                                              .arg(root.fmtInt(backend.activeSimulation.shoppingTotalCost))
                                              .arg(root.fmtDec(backend.activeSimulation.shoppingTotalWeight, 1))
                                              .arg(root.fmtDec(backend.activeSimulation.shoppingTotalVolume, 1))
                                              .arg(root.fmtDec(backend.activeSimulation.shoppingShipLoads, 2))
                                        font.pixelSize: 11; font.bold: true; color: theme.accent
                                    }
                                    ApexButton {
                                        primary: true
                                        compact: true
                                        visible: Number(backend.activeSimulation.shoppingTotalCost || 0) > 0
                                        text: qsTr("+ SEND ALL TO 06. TRIP")
                                        onClicked: backend.addPlanBuildToShopping()
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8
                                    SortHeader { Layout.preferredWidth: 42; text: qsTr("Mat"); sortKey: "ticker"; currentKey: root.shopSortKey; ascending: root.shopSortAsc; defaultAsc: true; toolTip: qsTr("Construction material ticker."); onToggled: function(k, a) { root.shopSortKey = k; root.shopSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 72; text: qsTr("Needed"); sortKey: "needed"; currentKey: root.shopSortKey; ascending: root.shopSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total construction units required by this plan (or diff vs live base)."); onToggled: function(k, a) { root.shopSortKey = k; root.shopSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 72; text: qsTr("Stock"); sortKey: "inStock"; currentKey: root.shopSortKey; ascending: root.shopSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Units you already own in Base Store / Warehouses."); onToggled: function(k, a) { root.shopSortKey = k; root.shopSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 72; text: qsTr("To Buy"); sortKey: "toBuy"; currentKey: root.shopSortKey; ascending: root.shopSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Net remaining units to purchase at the CX."); onToggled: function(k, a) { root.shopSortKey = k; root.shopSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 74; text: qsTr("Unit"); sortKey: "unitAsk"; currentKey: root.shopSortKey; ascending: root.shopSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Unit price at active CX Ask."); onToggled: function(k, a) { root.shopSortKey = k; root.shopSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 96; text: qsTr("Buy Cost"); sortKey: "totalCost"; currentKey: root.shopSortKey; ascending: root.shopSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total CX cost for To Buy units."); onToggled: function(k, a) { root.shopSortKey = k; root.shopSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 74; text: qsTr("Weight"); sortKey: "weight"; currentKey: root.shopSortKey; ascending: root.shopSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total shipping weight in metric tonnes (t)."); onToggled: function(k, a) { root.shopSortKey = k; root.shopSortAsc = a } }
                                    SortHeader { Layout.fillWidth: true; text: qsTr("Volume"); sortKey: "volume"; currentKey: root.shopSortKey; ascending: root.shopSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Total shipping volume in cubic meters (m³)."); onToggled: function(k, a) { root.shopSortKey = k; root.shopSortAsc = a } }
                                    Label { Layout.preferredWidth: 50; text: qsTr("Shop"); font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                                ListView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    spacing: 0
                                    model: root.sortRows(backend.activeSimulation.shoppingList || [], root.shopSortKey, root.shopSortAsc)
                                    delegate: Rectangle {
                                        required property int index
                                        required property var modelData
                                        width: ListView.view.width
                                        height: 40
                                        color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                        RowLayout {
                                            anchors.fill: parent
                                            spacing: 8
                                            Item { Layout.preferredWidth: 42; implicitHeight: 34; TickerChip { anchors.verticalCenter: parent.verticalCenter; ticker: modelData.ticker; tileSize: 34 } }
                                            Label { Layout.preferredWidth: 72; text: root.fmtInt(modelData.needed); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 72; text: root.fmtInt(modelData.inStock); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 72; text: root.fmtInt(modelData.toBuy); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight; color: Number(modelData.toBuy) > 0 ? theme.yellow : theme.green }
                                            Label { Layout.preferredWidth: 74; text: root.fmtDec(modelData.unitAsk, 1); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 96; text: root.fmtInt(modelData.totalCost); font.pixelSize: 11; font.bold: true; color: theme.accent; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 74; text: root.fmtDec(modelData.weight, 1) + " t"; font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.fillWidth: true; text: root.fmtDec(modelData.volume, 1) + " m³"; font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Item {
                                                Layout.preferredWidth: 50; implicitHeight: 22
                                                ApexButton {
                                                    anchors.centerIn: parent
                                                    visible: Number(modelData.toBuy || 0) > 0
                                                    compact: true; text: qsTr("+ SHOP")
                                                    onClicked: backend.requestShopPicker(modelData.ticker, Number(modelData.toBuy), "BUILD", 2)
                                                }
                                            }
                                        }
                                    }
                                }

                                Label {
                                    Layout.fillWidth: true
                                    visible: (backend.activeSimulation.shoppingList || []).length === 0
                                    text: qsTr("No additional buildings needed beyond live base (uncheck 'Diff vs Live Base' to see full build materials).")
                                    color: theme.muted
                                    font.pixelSize: 11
                                    wrapMode: Text.Wrap
                                }
                            }
                        }

                        // TAB 3: Compare Plans
                        Item {
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 4

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8
                                    SortHeader { Layout.preferredWidth: 165; text: qsTr("Plan"); sortKey: "name"; currentKey: root.cmpSortKey; ascending: root.cmpSortAsc; defaultAsc: true; onToggled: function(k, a) { root.cmpSortKey = k; root.cmpSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 68; text: qsTr("Planet"); sortKey: "planetId"; currentKey: root.cmpSortKey; ascending: root.cmpSortAsc; defaultAsc: true; onToggled: function(k, a) { root.cmpSortKey = k; root.cmpSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 46; text: qsTr("Area"); sortKey: "areaUsed"; currentKey: root.cmpSortKey; ascending: root.cmpSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.cmpSortKey = k; root.cmpSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 88; text: qsTr("Net/Day"); sortKey: "dailyNetProfit"; currentKey: root.cmpSortKey; ascending: root.cmpSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.cmpSortKey = k; root.cmpSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 64; text: qsTr("/Area"); sortKey: "profitPerArea"; currentKey: root.cmpSortKey; ascending: root.cmpSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.cmpSortKey = k; root.cmpSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 92; text: qsTr("CapEx"); sortKey: "totalCapEx"; currentKey: root.cmpSortKey; ascending: root.cmpSortAsc; horizontalAlignment: Text.AlignRight; onToggled: function(k, a) { root.cmpSortKey = k; root.cmpSortAsc = a } }
                                    SortHeader { Layout.preferredWidth: 88; text: qsTr("Δ Profit/d"); sortKey: "deltaProfit"; currentKey: root.cmpSortKey; ascending: root.cmpSortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Additional daily net profit gained compared to your live base plan."); onToggled: function(k, a) { root.cmpSortKey = k; root.cmpSortAsc = a } }
                                    SortHeader { Layout.fillWidth: true; text: qsTr("Marg. ROI"); sortKey: "marginalPayback"; currentKey: root.cmpSortKey; ascending: root.cmpSortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Marginal ROI payback days = Δ CapEx ÷ Δ Profit/d. Lower is faster payback!"); onToggled: function(k, a) { root.cmpSortKey = k; root.cmpSortAsc = a } }
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                                ListView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    spacing: 0
                                    model: root.sortRows(backend.planComparison, root.cmpSortKey, root.cmpSortAsc)
                                    delegate: Rectangle {
                                        required property int index
                                        required property var modelData
                                        width: ListView.view.width
                                        height: 24
                                        color: index % 2 === 1 ? theme.rowAlt : "transparent"

                                        RowLayout {
                                            anchors.fill: parent
                                            spacing: 8
                                            Label { Layout.preferredWidth: 165; text: modelData.name; font.pixelSize: 11; font.bold: true; elide: Text.ElideRight }
                                            Label { Layout.preferredWidth: 68; text: modelData.planetId; font.pixelSize: 11; color: theme.cyan }
                                            Label { Layout.preferredWidth: 46; text: String(modelData.areaUsed); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 88; text: root.fmtInt(modelData.dailyNetProfit); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight; color: Number(modelData.dailyNetProfit) >= 0 ? theme.green : theme.red }
                                            Label { Layout.preferredWidth: 64; text: root.fmtDec(modelData.profitPerArea, 1); font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 92; text: root.fmtInt(modelData.totalCapEx); font.pixelSize: 11; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                            Label { Layout.preferredWidth: 88; text: (Number(modelData.deltaProfit) >= 0 ? "+" : "") + root.fmtInt(modelData.deltaProfit); font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight; color: Number(modelData.deltaProfit) > 0 ? theme.green : (Number(modelData.deltaProfit) < 0 ? theme.red : theme.muted) }
                                            Label { Layout.fillWidth: true; text: Number(modelData.marginalPayback) > 0 ? qsTr("%1 d").arg(root.fmtDec(modelData.marginalPayback, 1)) : "—"; font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight; color: theme.accent }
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
