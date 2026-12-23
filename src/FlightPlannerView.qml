import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property int selectedStopIndex: 0
    property string layoutMode: "SPLIT" // SPLIT, MAP, MANIFEST
    property int overrideStopIndex: -1
    property string pendingActionType: "LOAD"
    property int optStartIdx: 0
    property int optEndMode: 0        // 0 = Open-ended, 1 = Return to Start, 2+ = specific stop (idx = mode - 2)
    property bool optMinimizeJumps: false
    property bool optRespectCargo: true
    property var optPreview: ({})
    property bool mapTourInteracted: false

    function resetMapTourFlag() {
        mapTourInteracted = false
    }

    function refreshOptimizePreview() {
        const endIdx = optEndMode >= 2 ? (optEndMode - 2) : -1
        const retStart = (optEndMode === 1)
        optPreview = backend.previewOptimizeFlight(optStartIdx, endIdx, retStart, optMinimizeJumps, optRespectCargo)
    }

    function openOptimizePopup() {
        const st = stopsArr()
        if (st.length < 2) return
        optStartIdx = 0
        optEndMode = (st.length >= 3 && st[0].locationId === st[st.length - 1].locationId)
                     ? (st.length - 1 + 2)
                     : (st.length >= 3 ? 0 : 0)
        optMinimizeJumps = false
        optRespectCargo = true
        refreshOptimizePreview()
        optimizePopup.open()
    }

    function fmtInt(v) {
        const _lang = translator.language
        return Number(v || 0).toLocaleString(Qt.locale(), "f", 0)
    }

    function fmtDec(v, d) {
        const _lang = translator.language
        return Number(v || 0).toLocaleString(Qt.locale(), "f", d)
    }

    function sim() {
        return backend.activeFlightSimulation || ({})
    }

    function stopsArr() {
        return sim().stops || []
    }

    function legsArr() {
        return sim().legs || []
    }

    function currentStop() {
        const st = stopsArr()
        if (st.length === 0) return null
        const idx = Math.max(0, Math.min(st.length - 1, selectedStopIndex))
        return st[idx]
    }

    function statusColor(tone) {
        if (tone === "green") return theme.green
        if (tone === "yellow") return theme.yellow
        if (tone === "red") return theme.red
        if (tone === "cyan") return theme.cyan
        return theme.muted
    }

    function actionColor(t) {
        if (t === "LOAD") return theme.cyan
        if (t === "UNLOAD") return theme.accent
        if (t === "BUY") return theme.yellow
        if (t === "SELL") return theme.green
        if (t === "REFUEL_SF" || t === "REFUEL_FF") return "#d68fff"
        return theme.foreground
    }

    function fitMapRoute() {
        galaxyMap.fitRoute()
    }

    function clampSelectedStop() {
        const n = stopsArr().length
        if (n === 0) selectedStopIndex = 0
        else if (selectedStopIndex >= n) selectedStopIndex = n - 1
    }

    Connections {
        target: backend
        function onFlightsChanged() {
            root.clampSelectedStop()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 4

        // Top Flight Control Bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 32
            color: theme.surface
            border.width: 1
            border.color: theme.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 6
                anchors.rightMargin: 6
                spacing: 5

                Label {
                    text: qsTr("FLIGHT:")
                    font.pixelSize: 10; font.bold: true; color: theme.muted
                }
                ApexSelect {
                    id: flightPicker
                    Layout.preferredWidth: 195
                    model: backend.flightsList
                    textRole: "name"
                    currentIndex: Math.max(0, Math.min((backend.flightsList || []).length - 1, backend.selectedFlightIndex))
                    onActivated: function(idx) {
                        backend.setSelectedFlightIndex(idx)
                        root.selectedStopIndex = 0
                        galaxyMap.fitRoute()
                    }
                }
                ApexButton {
                    text: qsTr("+ NEW")
                    primary: true; compact: true
                    onClicked: {
                        backend.createFlight("")
                        root.selectedStopIndex = 0
                    }
                }
                ApexButton {
                    text: qsTr("CLONE")
                    compact: true
                    enabled: (backend.flightsList || []).length > 0
                    onClicked: backend.cloneActiveFlight()
                }
                ApexButton {
                    text: qsTr("RENAME")
                    compact: true
                    enabled: (backend.flightsList || []).length > 0
                    onClicked: {
                        renameInput.text = backend.activeFlight.name || ""
                        renamePopup.open()
                        renameInput.forceActiveFocus()
                    }
                }
                ApexButton {
                    text: "×"
                    compact: true; danger: true
                    enabled: (backend.flightsList || []).length > 0
                    onClicked: backend.deleteActiveFlight()
                }
                ApexButton {
                    text: qsTr("+ CONTRACT")
                    compact: true
                    enabled: (backend.activeContractsForFlight || []).length > 0
                    onClicked: contractPopup.open()
                }

                Rectangle { Layout.fillHeight: true; Layout.topMargin: 5; Layout.bottomMargin: 5; implicitWidth: 1; color: theme.divider }

                Label {
                    text: qsTr("SHIP:")
                    font.pixelSize: 10; font.bold: true; color: theme.muted
                }
                ApexSelect {
                    id: shipPicker
                    Layout.preferredWidth: 225
                    enabled: (backend.flightsList || []).length > 0
                    model: backend.flightShipOptions
                    textRole: "label"
                    currentIndex: {
                        const sel = String(backend.activeFlight.shipSelector || "")
                        const opts = backend.flightShipOptions || []
                        for (let i = 0; i < opts.length; ++i) {
                            if (String(opts[i].id || "") === sel) return i
                        }
                        return 0
                    }
                    onActivated: function(idx) {
                        const opts = backend.flightShipOptions || []
                        if (idx >= 0 && idx < opts.length)
                            backend.setFlightShip(String(opts[idx].id || ""))
                    }
                }
                CheckBox {
                    visible: Boolean(backend.activeFlight.shipId)
                    checked: Boolean(backend.activeFlight.useLiveShipState)
                    text: qsTr("Live hold & fuel")
                    font.pixelSize: 10
                    onToggled: backend.setFlightUseLiveState(checked)
                }

                Item { Layout.fillWidth: true }

                RowLayout {
                    spacing: 2
                    ApexButton {
                        text: qsTr("SPLIT"); compact: true; primary: root.layoutMode === "SPLIT"
                        onClicked: root.layoutMode = "SPLIT"
                    }
                    ApexButton {
                        text: qsTr("MAP"); compact: true; primary: root.layoutMode === "MAP"
                        onClicked: root.layoutMode = "MAP"
                    }
                    ApexButton {
                        text: qsTr("MANIFEST"); compact: true; primary: root.layoutMode === "MANIFEST"
                        onClicked: root.layoutMode = "MANIFEST"
                    }
                }
            }
        }

        // 4 Compact Flight KPI Cards
        RowLayout {
            objectName: "flightKpiRow"
            Layout.fillWidth: true
            spacing: 4

            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Flight Status")
                value: root.sim().status || "EMPTY"
                subtitle: root.sim().firstAlert
                          ? root.sim().firstAlert
                          : ((root.legsArr().length > 0) ? qsTr("All legs clear on hold & fuel") : qsTr("Add stops to simulate"))
                accentColor: root.statusColor(root.sim().statusTone)
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Peak Hold Load")
                value: root.fmtDec(root.sim().peakWeight, 1) + "t / " + root.fmtDec(root.sim().peakVolume, 1) + "m³"
                subtitle: qsTr("Cap %1t / %2m³ (%3% peak)")
                          .arg(root.fmtInt(root.sim().weightCap || 500))
                          .arg(root.fmtInt(root.sim().volumeCap || 500))
                          .arg(root.fmtDec(root.sim().peakHoldPct, 1))
                accentColor: Number(root.sim().peakHoldPct || 0) > 100 ? theme.red
                             : (Number(root.sim().peakHoldPct || 0) > 90 ? theme.yellow : theme.cyan)
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Total Fuel Burn")
                value: root.fmtInt(root.sim().totalSfBurn) + " SF · " + root.fmtInt(root.sim().totalFfBurn) + " FF"
                subtitle: qsTr("Fuel cost: %1 %2 · Tanks %3/%4")
                          .arg(root.fmtInt(root.sim().totalFuelCost))
                          .arg(backend.currencyCode)
                          .arg(root.fmtInt(root.sim().startSf))
                          .arg(root.fmtInt(root.sim().startFf))
                accentColor: theme.yellow
            }
            KpiCard {
                Layout.fillWidth: true
                title: qsTr("Net Cash & Route")
                value: (Number(root.sim().netCashFlow || 0) >= 0 ? "+" : "")
                       + root.fmtInt(root.sim().netCashFlow) + " " + backend.currencyCode
                subtitle: qsTr("%1 jump(s) · %2 pc")
                          .arg(root.sim().totalJumps || 0)
                          .arg(root.fmtDec(root.sim().totalParsecs, 1))
                accentColor: Number(root.sim().netCashFlow || 0) >= 0 ? theme.green : theme.red
            }
        }

        // Main Split Workspace: Left Route Timeline | Right Map + Manifest/Cargo
        RowLayout {
            objectName: "flightPlannerWorkspace"
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 4

            // LEFT PANE: Ordered Stops & Leg Strips
            ApexTile {
                Layout.preferredWidth: 325
                Layout.minimumWidth: 280
                Layout.fillHeight: true
                cmd: "ROUTE"
                title: qsTr("Stops & Legs")
                metaText: qsTr("%1 stop(s)").arg(root.stopsArr().length)

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 5
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        ApexAutoComplete {
                            id: stopAddBox
                            Layout.fillWidth: true
                            items: backend.flightLocationOptions
                            placeholderText: qsTr("Add stop (AI1, Harmonia, ZV-896b)...")
                            onPicked: function(val) {
                                if (String(val || "").trim().length > 0) {
                                    backend.addFlightStop(val)
                                    stopAddBox.clear()
                                    root.selectedStopIndex = Math.max(0, root.stopsArr().length - 1)
                                    galaxyMap.fitRoute()
                                }
                            }
                        }
                        ApexButton {
                            text: qsTr("+ ADD")
                            primary: true; compact: true
                            enabled: stopAddBox.text.trim().length > 0
                            onClicked: {
                                backend.addFlightStop(stopAddBox.text)
                                stopAddBox.clear()
                                root.selectedStopIndex = Math.max(0, root.stopsArr().length - 1)
                                galaxyMap.fitRoute()
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        ApexButton {
                            objectName: "flightOptimizeBtn"
                            Layout.fillWidth: true
                            text: qsTr("⚡ OPTIMIZE ROUTE")
                            compact: true
                            enabled: root.stopsArr().length >= 2
                            onClicked: root.openOptimizePopup()
                        }
                    }

                    ListView {
                        id: timelineList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 3
                        model: root.stopsArr()

                        Label {
                            anchors.fill: parent
                            anchors.margins: 12
                            visible: root.stopsArr().length === 0
                            text: qsTr("No stops yet.\n\nClick + NEW, type a location above (e.g. Harmonia, AI1), click + CONTRACT, or click any star system on the galaxy map to add a stop.")
                            color: theme.muted; font.pixelSize: 11; wrapMode: Text.Wrap
                        }

                        delegate: ColumnLayout {
                            required property int index
                            required property var modelData
                            width: ListView.view.width
                            spacing: 2

                            readonly property var legObj: (index < root.legsArr().length) ? root.legsArr()[index] : null
                            readonly property bool isSel: index === root.selectedStopIndex

                            // Stop Card
                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: stopCol.implicitHeight + 8
                                color: isSel ? "#2c333b" : "#1c2026"
                                border.width: isSel ? 2 : 1
                                border.color: (modelData.alerts || []).length > 0 ? theme.red
                                              : (isSel ? theme.accent : theme.border)

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        root.selectedStopIndex = index
                                        const ar = (backend.galaxyMapData && backend.galaxyMapData.activeRoute)
                                                   ? backend.galaxyMapData.activeRoute.stops || [] : []
                                        if (index < ar.length && Number(ar[index].systemIdx) >= 0)
                                            galaxyMap.focusSystem(Number(ar[index].systemIdx))
                                    }
                                }

                                ColumnLayout {
                                    id: stopCol
                                    anchors.fill: parent
                                    anchors.margins: 4
                                    spacing: 2

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 4
                                        Rectangle {
                                            implicitWidth: 18; implicitHeight: 18
                                            Layout.preferredWidth: 18; Layout.preferredHeight: 18
                                            color: isSel ? theme.accent : theme.cyan
                                            Label {
                                                anchors.centerIn: parent
                                                text: String(index + 1)
                                                font.pixelSize: 10; font.bold: true; color: "#111419"
                                            }
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: modelData.label || modelData.locationId
                                            font.pixelSize: 11; font.bold: true
                                            color: modelData.isStation ? theme.accent : theme.foreground
                                            elide: Text.ElideRight
                                        }
                                        ApexButton {
                                            text: "↑"; compact: true; enabled: index > 0
                                            onClicked: backend.moveFlightStop(index, -1)
                                        }
                                        ApexButton {
                                            text: "↓"; compact: true; enabled: index + 1 < root.stopsArr().length
                                            onClicked: backend.moveFlightStop(index, 1)
                                        }
                                        ApexButton {
                                            text: "×"; compact: true; danger: true
                                            onClicked: backend.removeFlightStop(index)
                                        }
                                    }

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 6
                                        Label {
                                            text: qsTr("%1 act").arg((modelData.actions || []).length)
                                            font.pixelSize: 9; color: theme.cyan
                                        }
                                        Label {
                                            text: qsTr("Hold %1t/%2m³")
                                                  .arg(root.fmtDec(modelData.weightAfter, 0))
                                                  .arg(root.fmtDec(modelData.volumeAfter, 0))
                                            font.pixelSize: 9
                                            color: (modelData.overweight || modelData.overVolume) ? theme.red : theme.muted
                                        }
                                        Item { Layout.fillWidth: true }
                                        Label {
                                            text: qsTr("SF %1 · FF %2")
                                                  .arg(root.fmtInt(modelData.sfAfter))
                                                  .arg(root.fmtInt(modelData.ffAfter))
                                            font.pixelSize: 9; color: theme.yellow
                                        }
                                    }

                                    Label {
                                        visible: (modelData.alerts || []).length > 0
                                        Layout.fillWidth: true
                                        text: (modelData.alerts || []).join(" · ")
                                        font.pixelSize: 9; font.bold: true; color: theme.red; wrapMode: Text.Wrap
                                    }
                                    Label {
                                        visible: (modelData.stockWarnings || []).length > 0
                                        Layout.fillWidth: true
                                        text: "⚠ " + (modelData.stockWarnings || []).join(" · ")
                                        font.pixelSize: 9; color: theme.yellow; wrapMode: Text.Wrap
                                    }
                                }
                            }

                            // Leg Strip between Stop i and Stop i+1
                            Rectangle {
                                visible: legObj !== null
                                Layout.fillWidth: true
                                Layout.leftMargin: 12
                                implicitHeight: legCol.implicitHeight + 6
                                color: "#15191f"
                                border.width: 1
                                border.color: legObj ? root.statusColor(legObj.statusTone) : theme.border

                                ColumnLayout {
                                    id: legCol
                                    anchors.fill: parent
                                    anchors.margins: 3
                                    spacing: 2

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 4
                                        Label {
                                            Layout.fillWidth: true
                                            text: legObj
                                                  ? (legObj.reachable
                                                     ? (legObj.sameSystem
                                                        ? qsTr("L%1: In-system transit").arg(index + 1)
                                                        : qsTr("L%1: %2j · %3 pc").arg(index + 1).arg(legObj.jumpCount).arg(root.fmtDec(legObj.totalParsecs, 1)))
                                                     : qsTr("L%1: UNROUTABLE").arg(index + 1))
                                                  : ""
                                            font.pixelSize: 9; font.bold: true
                                            color: legObj ? root.statusColor(legObj.statusTone) : theme.muted
                                            elide: Text.ElideRight
                                        }
                                        ApexButton {
                                            text: legObj
                                                  ? ("-" + Math.round(legObj.sfBurn) + "SF / -" + Math.round(legObj.ffBurn) + "FF"
                                                     + ((legObj.sfOverridden || legObj.ffOverridden) ? "*" : ""))
                                                  : ""
                                            compact: true
                                            onClicked: {
                                                if (!legObj) return
                                                root.overrideStopIndex = index
                                                ovSfInput.text = legObj.sfOverridden ? String(Math.round(legObj.sfBurn)) : ""
                                                ovFfInput.text = legObj.ffOverridden ? String(Math.round(legObj.ffBurn)) : ""
                                                overridePopup.open()
                                            }
                                        }
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 4
                                        Label {
                                            Layout.fillWidth: true
                                            text: legObj ? legObj.routeText : ""
                                            font.pixelSize: 8; color: theme.muted; elide: Text.ElideMiddle
                                        }
                                        Label {
                                            text: legObj
                                                  ? qsTr("→ %1SF / %2FF left").arg(Math.round(legObj.sfAfter)).arg(Math.round(legObj.ffAfter))
                                                  : ""
                                            font.pixelSize: 8
                                            color: legObj && (legObj.sfAfter < 0 || legObj.ffAfter < 0) ? theme.red : theme.muted
                                        }
                                    }
                                    // Compact hold usage bar on this leg
                                    Rectangle {
                                        Layout.fillWidth: true; implicitHeight: 4; color: "#0e1217"
                                        Rectangle {
                                            height: parent.height
                                            width: legObj ? Math.max(0, Math.min(1, Number(legObj.holdPct || 0) / 100.0)) * parent.width : 0
                                            color: legObj && Number(legObj.holdPct || 0) > 100 ? theme.red
                                                   : (legObj && Number(legObj.holdPct || 0) > 90 ? theme.yellow : theme.cyan)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // RIGHT PANE: Galaxy Map (top) + Selected Stop Manifest & On-Board Cargo (bottom)
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 4

                // Interactive Zoomable Galaxy Map
                GalaxyMapView {
                    id: galaxyMap
                    objectName: "flightMapArea"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: root.layoutMode === "SPLIT" ? 290 : 500
                    visible: root.layoutMode === "SPLIT" || root.layoutMode === "MAP"
                    selectedStopIndex: root.selectedStopIndex
                    onStopSelected: function(idx) {
                        root.selectedStopIndex = idx
                    }
                    onAddStopRequested: function(locId) {
                        backend.addFlightStop(locId)
                        root.selectedStopIndex = Math.max(0, root.stopsArr().length - 1)
                    }
                    onMapControlUsed: root.mapTourInteracted = true
                }

                // Bottom Split: Stop Manifest | On-Board Cargo Leaving This Stop
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: root.layoutMode === "SPLIT" ? 260 : 500
                    visible: root.layoutMode === "SPLIT" || root.layoutMode === "MANIFEST"
                    spacing: 4

                    // Stop Manifest Tile
                    ApexTile {
                        objectName: "flightManifestTile"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 500
                        cmd: "MANIFEST"
                        title: root.currentStop()
                               ? qsTr("Stop #%1: %2").arg(root.selectedStopIndex + 1).arg(root.currentStop().label)
                               : qsTr("Select a Stop")
                        metaText: root.currentStop()
                                  ? qsTr("Fuel after: %1 SF / %2 FF")
                                    .arg(root.fmtInt(root.currentStop().sfAfter))
                                    .arg(root.fmtInt(root.currentStop().ffAfter))
                                  : ""

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 5
                            spacing: 4
                            enabled: root.currentStop() !== null

                            // Quick stop helper buttons
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                ApexButton {
                                    objectName: "flightFillFuelBtn"
                                    text: qsTr("+ FILL NEEDED FUEL")
                                    primary: true; compact: true
                                    onClicked: backend.fillExactFuelForStop(root.selectedStopIndex)
                                }
                                ApexButton {
                                    text: qsTr("LOAD SURPLUS")
                                    compact: true
                                    visible: Boolean(root.currentStop() && !root.currentStop().isStation)
                                    onClicked: backend.loadBaseSurplusAtStop(root.selectedStopIndex)
                                }
                                ApexButton {
                                    text: qsTr("UNLOAD ALL")
                                    compact: true
                                    visible: Boolean(root.currentStop() && !root.currentStop().isStation)
                                    onClicked: backend.unloadAllAtStop(root.selectedStopIndex)
                                }
                                ApexButton {
                                    text: qsTr("SELL ALL")
                                    compact: true
                                    visible: Boolean(root.currentStop() && root.currentStop().isStation)
                                    onClicked: backend.sellAllAtStop(root.selectedStopIndex)
                                }
                                Item { Layout.fillWidth: true }
                            }

                            // Add action row
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                ApexSelect {
                                    id: actTypeBox
                                    Layout.preferredWidth: 96
                                    model: ["LOAD", "UNLOAD", "BUY", "SELL", "REFUEL_SF", "REFUEL_FF"]
                                    onActivated: {
                                        root.pendingActionType = currentText
                                        if (currentText === "REFUEL_SF") actTickerBox.text = "SF"
                                        else if (currentText === "REFUEL_FF") actTickerBox.text = "FF"
                                    }
                                }
                                ApexAutoComplete {
                                    id: actTickerBox
                                    Layout.preferredWidth: 92
                                    items: backend.availableTickers
                                    placeholderText: qsTr("Ticker...")
                                }
                                QtyStepper {
                                    id: actQtyStepper
                                    tight: true
                                    value: 10
                                    inputWidth: 46
                                }
                                ApexButton {
                                    text: qsTr("+ ADD")
                                    primary: true; compact: true
                                    onClicked: {
                                        backend.addFlightAction(root.selectedStopIndex, actTypeBox.currentText,
                                                                actTickerBox.text, actQtyStepper.value)
                                        if (actTypeBox.currentText !== "REFUEL_SF" && actTypeBox.currentText !== "REFUEL_FF")
                                            actTickerBox.clear()
                                    }
                                }
                                Item { Layout.fillWidth: true }
                            }

                            // Actions List
                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: root.currentStop() ? (root.currentStop().actions || []) : []
                                Label {
                                    anchors.centerIn: parent
                                    visible: !root.currentStop() || ((root.currentStop().actions || []).length === 0)
                                    text: qsTr("No actions at this stop yet.")
                                    color: theme.muted; font.pixelSize: 10
                                }
                                delegate: Rectangle {
                                    required property int index
                                    required property var modelData
                                    width: ListView.view.width
                                    height: 30
                                    color: index % 2 === 1 ? theme.rowAlt : "transparent"
                                    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 4
                                        anchors.rightMargin: 4
                                        spacing: 5
                                        Label {
                                            Layout.preferredWidth: 66
                                            text: modelData.type
                                            font.pixelSize: 9; font.bold: true
                                            color: root.actionColor(modelData.type)
                                        }
                                        Label {
                                            Layout.preferredWidth: 62
                                            text: modelData.ticker
                                            font.pixelSize: 10; font.bold: true; color: theme.foreground
                                        }
                                        QtyStepper {
                                            Layout.preferredWidth: 192
                                            liveRow: true; tight: true; inputWidth: 42
                                            value: Math.round(Number(modelData.qty || 0))
                                            onDeltaClicked: function(d) {
                                                backend.updateFlightActionQty(root.selectedStopIndex, index,
                                                                              Number(modelData.qty || 0) + d)
                                            }
                                            onCustomCommitted: function(v) {
                                                backend.updateFlightActionQty(root.selectedStopIndex, index, v)
                                            }
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: root.fmtDec(modelData.weight, 1) + "t / " + root.fmtDec(modelData.volume, 1) + "m³"
                                                  + (modelData.warning ? (" · ⚠ " + modelData.warning) : "")
                                            font.pixelSize: 9
                                            color: modelData.warning ? theme.red : theme.muted
                                            elide: Text.ElideRight
                                        }
                                        ApexButton {
                                            text: "×"; compact: true; danger: true
                                            onClicked: backend.removeFlightAction(root.selectedStopIndex, index)
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // On-Board Cargo Leaving This Stop Tile
                    ApexTile {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 340
                        cmd: "CARGO"
                        title: qsTr("On-Board After Stop")
                        metaText: root.currentStop()
                                  ? qsTr("%1t / %2m³ (%3%)")
                                    .arg(root.fmtDec(root.currentStop().weightAfter, 1))
                                    .arg(root.fmtDec(root.currentStop().volumeAfter, 1))
                                    .arg(root.fmtDec(root.currentStop().holdPctAfter, 1))
                                  : ""
                        metaColor: root.currentStop() && (root.currentStop().overweight || root.currentStop().overVolume)
                                   ? theme.red : theme.cyan

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 5
                            spacing: 3

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label { Layout.preferredWidth: 46; text: qsTr("Mat"); font.pixelSize: 9; font.bold: true; color: theme.muted }
                                Label { Layout.preferredWidth: 48; text: qsTr("Qty"); font.pixelSize: 9; font.bold: true; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.fillWidth: true; text: qsTr("Weight / Vol"); font.pixelSize: 9; font.bold: true; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 38; text: qsTr("Hold"); font.pixelSize: 9; font.bold: true; color: theme.muted; horizontalAlignment: Text.AlignRight }
                                Label { Layout.preferredWidth: 68; text: qsTr("Pair"); font.pixelSize: 9; font.bold: true; color: theme.muted; horizontalAlignment: Text.AlignHCenter }
                            }
                            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: root.currentStop() ? (root.currentStop().cargoAfter || []) : []
                                Label {
                                    anchors.centerIn: parent
                                    visible: !root.currentStop() || ((root.currentStop().cargoAfter || []).length === 0)
                                    text: qsTr("Hold is empty leaving this stop.")
                                    color: theme.muted; font.pixelSize: 10
                                }
                                delegate: RowLayout {
                                    required property var modelData
                                    width: ListView.view.width
                                    height: 26
                                    spacing: 4
                                    TickerChip { ticker: modelData.ticker; amount: modelData.qty; tileSize: 22 }
                                    Label { Layout.preferredWidth: 48; text: root.fmtInt(modelData.qty); font.pixelSize: 10; font.bold: true; color: theme.foreground; horizontalAlignment: Text.AlignRight }
                                    Label {
                                        Layout.fillWidth: true
                                        text: root.fmtDec(modelData.totalWeight, 1) + "t / " + root.fmtDec(modelData.totalVolume, 1) + "m³"
                                        font.pixelSize: 9; color: theme.muted; horizontalAlignment: Text.AlignRight
                                    }
                                    Label { Layout.preferredWidth: 38; text: root.fmtDec(modelData.holdPct, 0) + "%"; font.pixelSize: 9; color: theme.cyan; horizontalAlignment: Text.AlignRight }
                                    ApexButton {
                                        Layout.preferredWidth: 68
                                        text: qsTr("→ DROP")
                                        compact: true
                                        enabled: root.selectedStopIndex + 1 < root.stopsArr().length
                                        onClicked: {
                                            const nxt = root.stopsArr()[root.selectedStopIndex + 1]
                                            backend.pairCargoDropoff(root.selectedStopIndex, root.selectedStopIndex + 1,
                                                                     modelData.ticker, modelData.qty,
                                                                     Boolean(nxt && nxt.isStation))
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

    // Rename Flight Popup
    Popup {
        id: renamePopup
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 300
        modal: true
        background: Rectangle { color: theme.surface; border.width: 1; border.color: theme.accent }
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 6
            Label { text: qsTr("RENAME FLIGHT"); font.pixelSize: 11; font.bold: true; color: theme.accent }
            ApexInput {
                id: renameInput
                Layout.fillWidth: true
                placeholderText: qsTr("Flight name...")
                onAccepted: {
                    backend.renameActiveFlight(text)
                    renamePopup.close()
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                ApexButton { text: qsTr("CANCEL"); compact: true; onClicked: renamePopup.close() }
                ApexButton {
                    text: qsTr("SAVE"); primary: true; compact: true
                    onClicked: {
                        backend.renameActiveFlight(renameInput.text)
                        renamePopup.close()
                    }
                }
            }
        }
    }

    // Contract Import Popup
    Popup {
        id: contractPopup
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 460
        height: 300
        modal: true
        background: Rectangle { color: theme.surface; border.width: 1; border.color: theme.accent }
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 6
            RowLayout {
                Layout.fillWidth: true
                Label { Layout.fillWidth: true; text: qsTr("IMPORT ACTIVE CONTRACT LEGS"); font.pixelSize: 11; font.bold: true; color: theme.accent }
                ApexButton { text: "×"; compact: true; onClicked: contractPopup.close() }
            }
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 4
                model: backend.activeContractsForFlight
                delegate: Rectangle {
                    required property var modelData
                    width: ListView.view.width
                    implicitHeight: cCol.implicitHeight + 10
                    color: "#1c2026"; border.width: 1; border.color: theme.border
                    RowLayout {
                        anchors.fill: parent; anchors.margins: 6; spacing: 6
                        ColumnLayout {
                            id: cCol
                            Layout.fillWidth: true; spacing: 2
                            Label { text: modelData.name + " · " + modelData.partner; font.pixelSize: 10; font.bold: true; color: theme.foreground }
                            Label { text: modelData.summary; font.pixelSize: 9; color: theme.cyan; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        }
                        ApexButton {
                            text: qsTr("+ IMPORT"); primary: true; compact: true
                            onClicked: {
                                backend.appendContractToFlight(modelData.id)
                                contractPopup.close()
                                galaxyMap.fitRoute()
                            }
                        }
                    }
                }
            }
        }
    }

    // Leg Fuel Override Popup
    Popup {
        id: overridePopup
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 280
        modal: true
        background: Rectangle { color: theme.surface; border.width: 1; border.color: theme.yellow }
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 6
            Label {
                text: qsTr("LEG %1 FUEL OVERRIDE (BLANK = AUTO)").arg(root.overrideStopIndex + 1)
                font.pixelSize: 10; font.bold: true; color: theme.yellow
            }
            RowLayout {
                Layout.fillWidth: true
                Label { text: "SF:"; font.pixelSize: 10; color: theme.muted; Layout.preferredWidth: 26 }
                ApexInput { id: ovSfInput; Layout.fillWidth: true; placeholderText: qsTr("Auto") }
            }
            RowLayout {
                Layout.fillWidth: true
                Label { text: "FF:"; font.pixelSize: 10; color: theme.muted; Layout.preferredWidth: 26 }
                ApexInput { id: ovFfInput; Layout.fillWidth: true; placeholderText: qsTr("Auto") }
            }
            RowLayout {
                Layout.fillWidth: true
                ApexButton {
                    text: qsTr("RESET AUTO"); compact: true
                    onClicked: {
                        backend.setFlightLegFuelOverride(root.overrideStopIndex, -1, -1)
                        overridePopup.close()
                    }
                }
                Item { Layout.fillWidth: true }
                ApexButton {
                    text: qsTr("APPLY"); primary: true; compact: true
                    onClicked: {
                        const sf = ovSfInput.text.trim().length > 0 ? Number(ovSfInput.text) : -1
                        const ff = ovFfInput.text.trim().length > 0 ? Number(ovFfInput.text) : -1
                        backend.setFlightLegFuelOverride(root.overrideStopIndex, isNaN(sf) ? -1 : sf, isNaN(ff) ? -1 : ff)
                        overridePopup.close()
                    }
                }
            }
        }
    }

    // Optimal Route Solver Popup
    Popup {
        id: optimizePopup
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 460
        modal: true
        background: Rectangle { color: theme.surface; border.width: 1; border.color: theme.accent }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 7

            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: qsTr("⚡ OPTIMIZE ROUTE ORDER")
                    font.pixelSize: 12; font.bold: true; color: theme.accent
                }
                ApexButton { text: "×"; compact: true; onClicked: optimizePopup.close() }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label { text: qsTr("Start:"); font.pixelSize: 10; color: theme.muted; Layout.preferredWidth: 52 }
                ApexSelect {
                    Layout.fillWidth: true
                    model: {
                        const out = []
                        const st = root.stopsArr()
                        for (let i = 0; i < st.length; ++i)
                            out.push((i + 1) + ". " + (st[i].label || st[i].locationId))
                        return out
                    }
                    currentIndex: root.optStartIdx
                    onActivated: function(idx) {
                        root.optStartIdx = idx
                        root.refreshOptimizePreview()
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label { text: qsTr("End:"); font.pixelSize: 10; color: theme.muted; Layout.preferredWidth: 52 }
                ApexSelect {
                    Layout.fillWidth: true
                    model: {
                        const out = [
                            qsTr("(Open-ended — Best Finish)"),
                            qsTr("(Return to Start)")
                        ]
                        const st = root.stopsArr()
                        for (let i = 0; i < st.length; ++i)
                            out.push((i + 1) + ". " + (st[i].label || st[i].locationId))
                        return out
                    }
                    currentIndex: root.optEndMode
                    onActivated: function(idx) {
                        root.optEndMode = idx
                        root.refreshOptimizePreview()
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Label { text: qsTr("Goal:"); font.pixelSize: 10; color: theme.muted; Layout.preferredWidth: 52 }
                ApexButton {
                    text: qsTr("MIN FUEL (FF / pc)")
                    compact: true; primary: !root.optMinimizeJumps
                    onClicked: {
                        root.optMinimizeJumps = false
                        root.refreshOptimizePreview()
                    }
                }
                ApexButton {
                    text: qsTr("MIN JUMPS")
                    compact: true; primary: root.optMinimizeJumps
                    onClicked: {
                        root.optMinimizeJumps = true
                        root.refreshOptimizePreview()
                    }
                }
                Item { Layout.fillWidth: true }
            }

            CheckBox {
                checked: root.optRespectCargo
                text: qsTr("Keep pickups before drop-offs (respect cargo & contract order)")
                font.pixelSize: 10
                onToggled: {
                    root.optRespectCargo = checked
                    root.refreshOptimizePreview()
                }
            }

            // Live Before vs Optimal comparison box
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: cmpCol.implicitHeight + 12
                color: "#15191f"
                border.width: 1
                border.color: Boolean(root.optPreview.improved) ? theme.green : theme.border

                ColumnLayout {
                    id: cmpCol
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 3

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("Current: %1j · %2 pc · %3 FF")
                                  .arg(root.optPreview.oldJumps || 0)
                                  .arg(root.fmtDec(root.optPreview.oldParsecs, 1))
                                  .arg(Math.round(Number(root.optPreview.oldFf || 0)))
                            font.pixelSize: 10; color: theme.muted
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: qsTr("Optimal: %1j · %2 pc · %3 FF")
                                  .arg(root.optPreview.newJumps || 0)
                                  .arg(root.fmtDec(root.optPreview.newParsecs, 1))
                                  .arg(Math.round(Number(root.optPreview.newFf || 0)))
                            font.pixelSize: 10; font.bold: true
                            color: Boolean(root.optPreview.improved) ? theme.green : theme.foreground
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: root.optPreview.message || ""
                        font.pixelSize: 10; font.bold: true
                        color: !Boolean(root.optPreview.valid) ? theme.red
                               : (Boolean(root.optPreview.improved) ? theme.green : theme.cyan)
                    }

                    Label {
                        visible: (root.optPreview.orderedLabels || []).length > 0
                        Layout.fillWidth: true
                        text: (root.optPreview.orderedLabels || []).join(" → ")
                        font.pixelSize: 9; color: theme.foreground; wrapMode: Text.Wrap
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Tip: You can still manually rearrange any stop with ↑ / ↓ afterwards.")
                font.pixelSize: 9; color: theme.muted
            }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                ApexButton { text: qsTr("CANCEL"); compact: true; onClicked: optimizePopup.close() }
                ApexButton {
                    text: qsTr("APPLY OPTIMAL ORDER")
                    primary: true; compact: true
                    enabled: Boolean(root.optPreview.valid)
                    onClicked: {
                        const endIdx = root.optEndMode >= 2 ? (root.optEndMode - 2) : -1
                        const retStart = (root.optEndMode === 1)
                        backend.applyOptimizeFlight(root.optStartIdx, endIdx, retStart,
                                                    root.optMinimizeJumps, root.optRespectCargo)
                        optimizePopup.close()
                        root.selectedStopIndex = 0
                        galaxyMap.fitRoute()
                    }
                }
            }
        }
    }
}
