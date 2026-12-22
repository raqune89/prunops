import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Standalone floating APEX Inspector Buffer Window (GOAL / MAT / BLD / SHP / PLI).
// Mimics Prosperous Universe's clickable APEX buffers with back-history navigation
// so clicking any goal, material chip, ship, building, or planet opens full details.
Window {
    id: inspectorWin
    objectName: "inspector"
    width: 640
    height: 560
    minimumWidth: 480
    minimumHeight: 380
    visible: false
    flags: Qt.Window | Qt.FramelessWindowHint
    title: "PRUN OPS // " + (kind || "BUFFER") + (entityId ? (" " + entityId) : "")
    color: theme.background

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    property bool rightToLeft: false
    property string kind: ""      // "GOAL", "MAT", "BLD", "SHP", "PLI"
    property string entityId: ""
    property var dataMap: ({})
    property var history: []
    property int matInShopping: 0
    readonly property bool opened: visible

    signal requestEditGoal(var goalRow)
    signal requestPlanCreated()

    function fmtInt(v) {
        return Math.round(Number(v || 0)).toLocaleString(Qt.locale(), 'f', 0)
    }
    function fmtDec(v, d) {
        return Number(v || 0).toLocaleString(Qt.locale(), 'f', d)
    }

    function loadEntity(k, id, pushHistory) {
        const uk = String(k || "").toUpperCase()
        const uid = String(id || "")
        if (!uk || !uid)
            return

        if (pushHistory && kind.length > 0 && entityId.length > 0 && (kind !== uk || entityId !== uid)) {
            const nextHist = history.slice(-19)
            nextHist.push({ kind: kind, id: entityId })
            history = nextHist
        }

        kind = uk
        entityId = uid
        refreshData()

        if (!dataMap || Object.keys(dataMap).length === 0)
            return

        scrollView.contentY = 0
        show()
        raise()
        requestActivate()
    }

    function refreshData() {
        if (kind === "GOAL")
            dataMap = backend.inspectGoal(parseInt(entityId, 10))
        else if (kind === "CONTD")
            dataMap = backend.inspectContract(entityId)
        else if (kind === "MAT")
            dataMap = backend.inspectMaterial(entityId)
        else if (kind === "BLD")
            dataMap = backend.inspectBuilding(entityId)
        else if (kind === "SHP")
            dataMap = backend.inspectShip(entityId)
        else if (kind === "PLI")
            dataMap = backend.inspectPlanet(entityId)
        else
            dataMap = ({})

        if (kind === "SHP" && dataMap && dataMap.registration)
            shipAliasInput.text = dataMap.customAlias || ""
        if (kind === "MAT" && dataMap && dataMap.ticker)
            matInShopping = Math.round(backend.shoppingQtyForTicker(dataMap.ticker))
        else
            matInShopping = 0
    }

    function goBack() {
        if (history.length === 0)
            return
        const nextHist = history.slice()
        const prev = nextHist.pop()
        history = nextHist
        loadEntity(prev.kind, prev.id, false)
    }

    function closeWindow() {
        hide()
    }

    Connections {
        target: backend
        function onDataChanged() { if (inspectorWin.visible) inspectorWin.refreshData() }
        function onGoalsChanged() { if (inspectorWin.visible && (inspectorWin.kind === "GOAL" || inspectorWin.kind === "CONTD")) inspectorWin.refreshData() }
        function onPlansChanged() { if (inspectorWin.visible) inspectorWin.refreshData() }
        function onHaulChanged() { if (inspectorWin.visible && inspectorWin.kind === "MAT") inspectorWin.refreshData() }
    }

    Shortcut {
        sequence: "Escape"
        enabled: inspectorWin.visible && inspectorWin.active
        onActivated: {
            if (inspectorShopPopup.opened)
                inspectorShopPopup.close()
            else if (activeFocusItem && activeFocusItem instanceof TextInput)
                activeFocusItem.focus = false
            else
                inspectorWin.hide()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        LayoutMirroring.enabled: inspectorWin.rightToLeft
        LayoutMirroring.childrenInherit: true

        // APEX Buffer Header Bar (drag to move frameless window)
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 30
            color: theme.header

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.SizeAllCursor
                onPressed: inspectorWin.startSystemMove()
            }

            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 6

                ApexButton {
                    compact: true
                    visible: inspectorWin.history.length > 0
                    text: qsTr("← BACK")
                    onClicked: inspectorWin.goBack()
                }

                Rectangle {
                    implicitWidth: kindLbl.implicitWidth + 10
                    implicitHeight: 18
                    color: inspectorWin.kind === "CONTD" ? "#103242" : "#332a17"
                    border.width: 1
                    border.color: inspectorWin.kind === "CONTD" ? theme.cyan : theme.accent
                    Label {
                        id: kindLbl
                        anchors.centerIn: parent
                        text: inspectorWin.kind || "INFO"
                        font.pixelSize: 9; font.bold: true
                        color: inspectorWin.kind === "CONTD" ? theme.cyan : theme.accent
                    }
                }

                Label {
                    Layout.fillWidth: true
                    text: {
                        const d = inspectorWin.dataMap || {}
                        if (inspectorWin.kind === "GOAL") return (d.id || "") + " · " + (d.phase || "") + " · " + (d.title || "")
                        if (inspectorWin.kind === "CONTD") return "#" + (d.contractLocalId || "") + " · " + (d.name || "")
                        if (inspectorWin.kind === "MAT") return (d.ticker || "") + " — " + (d.name || "")
                        if (inspectorWin.kind === "BLD") return (d.ticker || "") + " — " + (d.name || "")
                        if (inspectorWin.kind === "SHP") return (d.name || "") + " (" + (d.registration || "") + ")"
                        if (inspectorWin.kind === "PLI") return (d.name || "") + " (" + (d.naturalId || "") + ")"
                        return ""
                    }
                    font.pixelSize: 11; font.bold: true; color: "#eceff2"
                    elide: Text.ElideRight
                }

                ApexButton {
                    compact: true
                    text: qsTr("CLOSE")
                    onClicked: inspectorWin.hide()
                }
            }
        }

        // Scrollable Buffer Content
        Flickable {
            id: scrollView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: bodyCol.implicitHeight + 20
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            ColumnLayout {
                id: bodyCol
                width: scrollView.width - 16
                x: 8
                y: 8
                spacing: 8

                // =============================================================
                // 1. GOAL INSPECTOR BUFFER
                // =============================================================
                ColumnLayout {
                    visible: inspectorWin.kind === "GOAL"
                    Layout.fillWidth: true
                    spacing: 8

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: goalHeadCol.implicitHeight + 20
                        color: Boolean(inspectorWin.dataMap.readyToAck) ? "#19291c" : theme.surface
                        border.width: 1
                        border.color: Boolean(inspectorWin.dataMap.readyToAck) ? theme.green : theme.border

                        ColumnLayout {
                            id: goalHeadCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 8

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Label { text: inspectorWin.dataMap.id || ""; font.pixelSize: 11; font.bold: true; color: theme.cyan }
                                Label { text: inspectorWin.dataMap.phase || ""; font.pixelSize: 10; color: theme.muted }
                                Label { text: "· " + (inspectorWin.dataMap.type || ""); font.pixelSize: 10; color: theme.muted }
                                Item { Layout.fillWidth: true }
                                Rectangle {
                                    implicitWidth: gStatLbl.implicitWidth + 10
                                    implicitHeight: 18
                                    color: Boolean(inspectorWin.dataMap.readyToAck) ? "#1f3d26"
                                         : (Boolean(inspectorWin.dataMap.archived) ? "#1c2d38" : "#332a17")
                                    border.width: 1
                                    border.color: Boolean(inspectorWin.dataMap.readyToAck) ? theme.green
                                                : (Boolean(inspectorWin.dataMap.archived) ? theme.cyan : theme.accent)
                                    Label {
                                        id: gStatLbl
                                        anchors.centerIn: parent
                                        text: inspectorWin.dataMap.status || ""
                                        font.pixelSize: 9; font.bold: true
                                        color: Boolean(inspectorWin.dataMap.readyToAck) ? theme.green
                                             : (Boolean(inspectorWin.dataMap.archived) ? theme.cyan : theme.accent)
                                    }
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                text: inspectorWin.dataMap.title || ""
                                font.pixelSize: 14; font.bold: true
                                color: "#f0f3f6"
                                wrapMode: Text.Wrap
                            }

                            // Full-width Progress Bar + Numbers
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Rectangle {
                                    Layout.fillWidth: true
                                    implicitHeight: 12
                                    color: "#141619"
                                    border.width: 1; border.color: "#44494f"
                                    Rectangle {
                                        anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                        width: Math.max(0, Math.min(1, Number(inspectorWin.dataMap.pct || 0) / 100.0)) * (parent.width - 2)
                                        color: Number(inspectorWin.dataMap.pct || 0) >= 100 ? theme.green : theme.accent
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        text: qsTr("Progress: %1 / %2 (%3%)")
                                              .arg(inspectorWin.fmtDec(inspectorWin.dataMap.current, Number(inspectorWin.dataMap.target || 0) <= 20 ? 1 : 0))
                                              .arg(inspectorWin.fmtDec(inspectorWin.dataMap.target, Number(inspectorWin.dataMap.target || 0) <= 20 ? 1 : 0))
                                              .arg(inspectorWin.fmtDec(inspectorWin.dataMap.pct, 0))
                                        font.pixelSize: 11; font.bold: true; color: theme.foreground
                                    }
                                    Item { Layout.fillWidth: true }
                                    Label {
                                        text: qsTr("ETA: %1").arg(inspectorWin.dataMap.eta || "—")
                                        font.pixelSize: 11; font.bold: true
                                        color: inspectorWin.dataMap.eta === "Ready!" ? theme.green : theme.cyan
                                    }
                                }
                            }

                            Label {
                                visible: Boolean(inspectorWin.dataMap.archived) && (inspectorWin.dataMap.completedDate || "").length > 0
                                text: qsTr("Completed & archived on: %1").arg(inspectorWin.dataMap.completedDate || "")
                                font.pixelSize: 10; color: theme.cyan
                            }
                        }
                    }

                    // Full Notes / Rationale Box
                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: gNotesLbl.implicitHeight + 42
                        cmd: "NOTES"
                        title: qsTr("Goal Details & Rationale")
                        Label {
                            id: gNotesLbl
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            text: (inspectorWin.dataMap.notes || "").length > 0
                                  ? inspectorWin.dataMap.notes
                                  : qsTr("No extra notes recorded for this goal.")
                            font.pixelSize: 11; color: theme.foreground
                            wrapMode: Text.Wrap; lineHeight: 1.3
                        }
                    }

                    // Live Telemetry Breakdown
                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: gDetCol.implicitHeight + 40
                        cmd: "LIVE"
                        title: qsTr("Live Telemetry & Tracking")
                        ColumnLayout {
                            id: gDetCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 5
                            Repeater {
                                model: inspectorWin.dataMap.detailLines || []
                                delegate: Label {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    text: "• " + String(modelData)
                                    font.pixelSize: 11; color: theme.foreground
                                    wrapMode: Text.Wrap
                                }
                            }
                        }
                    }

                    // Goal Action Bar
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        ApexButton {
                            visible: !Boolean(inspectorWin.dataMap.archived)
                            primary: Boolean(inspectorWin.dataMap.readyToAck)
                            text: qsTr("✓ ACK & ARCHIVE")
                            onClicked: {
                                backend.acknowledgeGoal(Number(inspectorWin.dataMap.index))
                                inspectorWin.refreshData()
                            }
                        }
                        ApexButton {
                            visible: Boolean(inspectorWin.dataMap.archived)
                            text: qsTr("RESTORE TO ACTIVE")
                            onClicked: {
                                backend.restoreGoal(Number(inspectorWin.dataMap.index))
                                inspectorWin.refreshData()
                            }
                        }
                        ApexButton {
                            text: qsTr("EDIT GOAL")
                            onClicked: inspectorWin.requestEditGoal(inspectorWin.dataMap)
                        }
                        Item { Layout.fillWidth: true }
                        ApexButton {
                            danger: true
                            text: qsTr("DELETE")
                            onClicked: {
                                backend.deleteGoal(Number(inspectorWin.dataMap.index))
                                inspectorWin.hide()
                            }
                        }
                    }
                }

                // =============================================================
                // 1B. ACTIVE CONTRACT INSPECTOR BUFFER (CONTD)
                // =============================================================
                ColumnLayout {
                    visible: inspectorWin.kind === "CONTD"
                    Layout.fillWidth: true
                    spacing: 8

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: contHeadCol.implicitHeight + 20
                        color: Boolean(inspectorWin.dataMap.fulfilled) ? "#19291c"
                             : (Boolean(inspectorWin.dataMap.overdue) ? "#2e171b" : "#142530")
                        border.width: 1
                        border.color: Boolean(inspectorWin.dataMap.fulfilled) ? theme.green
                                    : (Boolean(inspectorWin.dataMap.overdue) ? theme.red : theme.cyan)

                        ColumnLayout {
                            id: contHeadCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 8

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Label { text: qsTr("IN-GAME CONTRACT #%1").arg(inspectorWin.dataMap.contractLocalId || ""); font.pixelSize: 10; font.bold: true; color: theme.cyan }
                                Label { text: "· " + (inspectorWin.dataMap.party || ""); font.pixelSize: 10; color: theme.accent }
                                Item { Layout.fillWidth: true }
                                Rectangle {
                                    implicitWidth: cStatLbl.implicitWidth + 10
                                    implicitHeight: 18
                                    color: Boolean(inspectorWin.dataMap.fulfilled) ? "#1f3d26"
                                         : (Boolean(inspectorWin.dataMap.overdue) ? "#4a1b22" : "#103242")
                                    border.width: 1
                                    border.color: Boolean(inspectorWin.dataMap.fulfilled) ? theme.green
                                                : (Boolean(inspectorWin.dataMap.overdue) ? theme.red : theme.cyan)
                                    Label {
                                        id: cStatLbl
                                        anchors.centerIn: parent
                                        text: inspectorWin.dataMap.status || "OPEN"
                                        font.pixelSize: 9; font.bold: true
                                        color: Boolean(inspectorWin.dataMap.fulfilled) ? theme.green
                                             : (Boolean(inspectorWin.dataMap.overdue) ? theme.red : theme.cyan)
                                    }
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                text: inspectorWin.dataMap.name || ""
                                font.pixelSize: 14; font.bold: true; color: "#f0f3f6"
                                wrapMode: Text.Wrap
                            }

                            Label {
                                Layout.fillWidth: true
                                text: qsTr("Counterparty: %1  ·  Due: %2 (%3)")
                                      .arg(inspectorWin.dataMap.partner || "—")
                                      .arg(inspectorWin.dataMap.dueCountdown || "—")
                                      .arg(inspectorWin.dataMap.dueDateStr || "—")
                                font.pixelSize: 11; color: Boolean(inspectorWin.dataMap.overdue) ? theme.red : theme.cyan
                                wrapMode: Text.Wrap
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Rectangle {
                                    Layout.fillWidth: true
                                    implicitHeight: 10
                                    color: "#141619"
                                    border.width: 1; border.color: "#44494f"
                                    Rectangle {
                                        anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.margins: 1
                                        width: Math.max(0, Math.min(1, Number(inspectorWin.dataMap.pct || 0) / 100.0)) * (parent.width - 2)
                                        color: Number(inspectorWin.dataMap.pct || 0) >= 100 ? theme.green : theme.cyan
                                    }
                                }
                                Label {
                                    text: qsTr("Conditions fulfilled: %1 / %2 (%3%) — synced live from FIO")
                                          .arg(inspectorWin.dataMap.fulfilledCount || 0)
                                          .arg(inspectorWin.dataMap.totalCount || 0)
                                          .arg(inspectorWin.fmtDec(inspectorWin.dataMap.pct, 0))
                                    font.pixelSize: 10; color: theme.foreground
                                }
                            }
                        }
                    }

                    ApexTile {
                        visible: (inspectorWin.dataMap.preamble || "").length > 0
                        Layout.fillWidth: true
                        implicitHeight: cPreLbl.implicitHeight + 38
                        cmd: "TERMS"
                        title: qsTr("Contract Preamble / Notes")
                        Label {
                            id: cPreLbl
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            text: inspectorWin.dataMap.preamble || ""
                            font.pixelSize: 11; color: theme.foreground
                            wrapMode: Text.Wrap; lineHeight: 1.25
                        }
                    }

                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: cCondCol.implicitHeight + 40
                        cmd: "COND"
                        title: qsTr("Contract Conditions")
                        metaText: qsTr("%1 total").arg(inspectorWin.dataMap.totalCount || 0)

                        ColumnLayout {
                            id: cCondCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 8
                            spacing: 6

                            Repeater {
                                model: inspectorWin.dataMap.conditions || []
                                delegate: Rectangle {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    implicitHeight: condRow.implicitHeight + 12
                                    color: Boolean(modelData.fulfilled) ? "#19291c" : "#1b1e23"
                                    border.width: 1
                                    border.color: Boolean(modelData.fulfilled) ? theme.green : (Boolean(modelData.isMine) ? theme.accent : theme.border)

                                    RowLayout {
                                        id: condRow
                                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                                        anchors.margins: 6
                                        spacing: 8

                                        TickerChip {
                                            visible: (modelData.materialTicker || "").length > 0
                                            ticker: modelData.materialTicker || ""
                                            amount: Number(modelData.materialAmount || 0)
                                            tileSize: 34
                                        }

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 4
                                            RowLayout {
                                                Layout.fillWidth: true
                                                spacing: 6
                                                Label {
                                                    Layout.fillWidth: true
                                                    text: "#" + String(modelData.index) + "  " + (modelData.description || "")
                                                    font.pixelSize: 11; font.bold: true; color: "#eceff2"
                                                    wrapMode: Text.Wrap
                                                }
                                                Rectangle {
                                                    implicitWidth: partyTag.implicitWidth + 8; implicitHeight: 15
                                                    color: Boolean(modelData.isMine) ? "#3a2c12" : "#1e2730"
                                                    border.width: 1; border.color: Boolean(modelData.isMine) ? theme.accent : "#4e6270"
                                                    Label {
                                                        id: partyTag
                                                        anchors.centerIn: parent
                                                        text: Boolean(modelData.isMine) ? qsTr("YOUR ACTION") : (modelData.party || "PARTNER")
                                                        font.pixelSize: 8; font.bold: true
                                                        color: Boolean(modelData.isMine) ? theme.accent : theme.cyan
                                                    }
                                                }
                                                Label {
                                                    text: Boolean(modelData.fulfilled) ? qsTr("✓ FULFILLED") : (modelData.status || "PENDING")
                                                    font.pixelSize: 9; font.bold: true
                                                    color: Boolean(modelData.fulfilled) ? theme.green : theme.accent
                                                }
                                            }

                                            // Clickable deep-link pills matching PrUn's interactive contract conditions
                                            Flow {
                                                Layout.fillWidth: true
                                                spacing: 6

                                                ApexButton {
                                                    compact: true
                                                    visible: (modelData.address || "").length > 0
                                                    text: qsTr("📍 %1 → 04. FINDER").arg(modelData.address || "")
                                                    onClicked: backend.navigateTo("FINDER", modelData.addressQuery || modelData.address)
                                                }

                                                ApexButton {
                                                    compact: true
                                                    visible: (modelData.destination || "").length > 0
                                                    text: qsTr("→ %1 (04. FINDER)").arg(modelData.destination || "")
                                                    onClicked: backend.navigateTo("FINDER", modelData.destinationQuery || modelData.destination)
                                                }

                                                ApexButton {
                                                    compact: true
                                                    visible: (modelData.materialTicker || "").length > 0
                                                    text: qsTr("%1 → 05. MARKET").arg(modelData.materialTicker || "")
                                                    onClicked: backend.navigateTo("MARKET", modelData.materialTicker)
                                                }

                                                ApexButton {
                                                    compact: true
                                                    visible: (modelData.quickPage || "").length > 0
                                                    text: modelData.quickLabel || ""
                                                    onClicked: backend.navigateTo(modelData.quickPage, "")
                                                }

                                                Label {
                                                    visible: (modelData.dependencies || "").length > 0
                                                    height: 20
                                                    verticalAlignment: Text.AlignVCenter
                                                    text: modelData.dependencies || ""
                                                    font.pixelSize: 10; color: theme.muted
                                                }

                                                Label {
                                                    visible: (modelData.deadlineText || "—") !== "—"
                                                    height: 20
                                                    verticalAlignment: Text.AlignVCenter
                                                    text: qsTr("Deadline: %1").arg(modelData.deadlineText || "")
                                                    font.pixelSize: 10; color: theme.cyan
                                                }
                                            }
                                        }

                                        ApexButton {
                                            compact: true
                                            visible: !Boolean(modelData.fulfilled)
                                                     && Boolean(modelData.isMine)
                                                     && (modelData.type === "DELIVERY" || modelData.type === "PROVISION")
                                                     && (modelData.materialTicker || "").length > 0
                                                     && Number(modelData.materialAmount || 0) > 0
                                            text: qsTr("+ SHOP")
                                            onClicked: inspectorShopPopup.openFor(modelData.materialTicker, Number(modelData.materialAmount), "MANUAL", 1)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // =============================================================
                // 2. MATERIAL INSPECTOR BUFFER (MAT)
                // =============================================================
                ColumnLayout {
                    visible: inspectorWin.kind === "MAT"
                    Layout.fillWidth: true
                    spacing: 8

                    // Header Summary + Quick Trade Actions
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: matTopCol.implicitHeight + 18
                        color: theme.surface
                        border.width: 1; border.color: theme.border

                        ColumnLayout {
                            id: matTopCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 9
                            spacing: 8

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10
                                TickerChip {
                                    ticker: inspectorWin.dataMap.ticker || ""
                                    category: inspectorWin.dataMap.category || ""
                                    tileSize: 48
                                    clickable: false
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Label {
                                        text: (inspectorWin.dataMap.ticker || "") + " — " + (inspectorWin.dataMap.name || "")
                                        font.pixelSize: 13; font.bold: true; color: "#f0f3f6"
                                        wrapMode: Text.Wrap
                                    }
                                    Label {
                                        text: qsTr("%1  ·  Weight: %2 t  ·  Volume: %3 m³  ·  Owned: %4")
                                              .arg(inspectorWin.dataMap.category || "")
                                              .arg(inspectorWin.fmtDec(inspectorWin.dataMap.weight, 3))
                                              .arg(inspectorWin.fmtDec(inspectorWin.dataMap.volume, 3))
                                              .arg(inspectorWin.fmtInt(inspectorWin.dataMap.totalOwned))
                                        font.pixelSize: 10; color: theme.cyan
                                        wrapMode: Text.Wrap
                                    }
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 6
                                    Label { text: qsTr("Qty:"); font.pixelSize: 10; color: theme.muted }
                                    QtyStepper {
                                        id: matActionQty
                                        tight: true
                                        value: 10
                                        minValue: 1
                                        inputWidth: 48
                                        onAccepted: function(v) {
                                            if (v > 0)
                                                backend.addShoppingItem(inspectorWin.dataMap.ticker, v, "MANUAL", 2)
                                        }
                                    }
                                    Label {
                                        visible: inspectorWin.matInShopping > 0
                                        text: qsTr("In 06. TRIP: %1").arg(inspectorWin.fmtInt(inspectorWin.matInShopping))
                                        font.pixelSize: 10; font.bold: true; color: theme.cyan
                                    }
                                    Item { Layout.fillWidth: true }
                                    ApexButton {
                                        text: qsTr("05. MARKET ↗")
                                        onClicked: backend.navigateTo("MARKET", inspectorWin.dataMap.ticker)
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 6
                                    ApexButton {
                                        primary: true
                                        text: qsTr("+ BUY IN 06. TRIP")
                                        onClicked: {
                                            const q = Math.max(1, matActionQty.value)
                                            backend.addShoppingItem(inspectorWin.dataMap.ticker, q, "MANUAL", 2)
                                        }
                                    }
                                    ApexButton {
                                        visible: inspectorWin.matInShopping > 0
                                        danger: true
                                        text: qsTr("− REMOVE FROM TRIP")
                                        onClicked: {
                                            const q = Math.max(1, matActionQty.value)
                                            backend.adjustShoppingTicker(inspectorWin.dataMap.ticker, -q, "MANUAL", 2)
                                        }
                                    }
                                    ApexButton {
                                        text: qsTr("+ SELL IN HAUL OUT")
                                        onClicked: {
                                            const q = Math.max(1, matActionQty.value)
                                            backend.addHaulItem(inspectorWin.dataMap.ticker, q)
                                        }
                                    }
                                    Item { Layout.fillWidth: true }
                                }
                            }
                        }
                    }

                    // CX Order Book Tile
                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: cxGrid.implicitHeight + 40
                        cmd: "CX"
                        title: qsTr("%1 Market Order Book").arg(inspectorWin.dataMap.exchange || "AI1")
                        metaText: qsTr("Spread %1%").arg(inspectorWin.fmtDec(inspectorWin.dataMap.spreadPct, 1))
                        metaColor: Number(inspectorWin.dataMap.spreadPct || 0) > 15 ? theme.yellow : theme.cyan

                        GridLayout {
                            id: cxGrid
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            columns: 6
                            columnSpacing: 12
                            rowSpacing: 4
                            Label { text: qsTr("Ask"); font.pixelSize: 10; color: theme.muted }
                            Label { text: qsTr("Bid"); font.pixelSize: 10; color: theme.muted }
                            Label { text: qsTr("Avg"); font.pixelSize: 10; color: theme.muted }
                            Label { text: qsTr("Supply"); font.pixelSize: 10; color: theme.muted }
                            Label { text: qsTr("Demand"); font.pixelSize: 10; color: theme.muted }
                            Label { text: qsTr("Traded"); font.pixelSize: 10; color: theme.muted }

                            Label { text: inspectorWin.fmtDec(inspectorWin.dataMap.ask, 2); font.pixelSize: 11; font.bold: true; color: theme.accent }
                            Label { text: inspectorWin.fmtDec(inspectorWin.dataMap.bid, 2); font.pixelSize: 11; font.bold: true; color: theme.green }
                            Label { text: inspectorWin.fmtDec(inspectorWin.dataMap.avg, 2); font.pixelSize: 11; color: theme.foreground }
                            Label { text: inspectorWin.fmtInt(inspectorWin.dataMap.supply); font.pixelSize: 11; color: theme.foreground }
                            Label { text: inspectorWin.fmtInt(inspectorWin.dataMap.demand); font.pixelSize: 11; color: theme.cyan }
                            Label { text: inspectorWin.fmtInt(inspectorWin.dataMap.traded); font.pixelSize: 11; color: theme.muted }
                        }
                    }

                    // Live Burn / Safe-Sell Tile (if tracked on base)
                    ApexTile {
                        visible: Boolean(inspectorWin.dataMap.hasBurn)
                        Layout.fillWidth: true
                        implicitHeight: burnDetCol.implicitHeight + 40
                        cmd: "BURN"
                        title: qsTr("Live Base Burn, Queue & Safe-to-Sell")
                        metaText: (inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.status : "") || ""
                        metaColor: {
                            const s = inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.status : ""
                            return (s === "RESTOCK!" || s === "SHORT Q!") ? theme.red : (s === "WATCH" ? theme.yellow : theme.green)
                        }

                        ColumnLayout {
                            id: burnDetCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 14
                                Label { text: qsTr("Role: %1").arg(inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.role : ""); font.pixelSize: 11; color: theme.cyan }
                                Label { text: qsTr("Use/d: %1").arg(inspectorWin.fmtDec(inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.dailyBurn : 0, 1)); font.pixelSize: 11 }
                                Label { text: qsTr("Queued: %1").arg(inspectorWin.fmtInt(inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.queued : 0)); font.pixelSize: 11; color: theme.cyan }
                                Label { text: qsTr("Days: %1").arg(Number(inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.daysLeft : 0) > 900 ? "∞" : inspectorWin.fmtDec(inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.daysLeft : 0, 1)); font.pixelSize: 11; font.bold: true }
                                Label { text: qsTr("Safe Sell: %1").arg(inspectorWin.fmtInt(inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.safeSell : 0)); font.pixelSize: 11; font.bold: true; color: theme.green }
                            }
                            RowLayout {
                                visible: Number(inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.buy14d : 0) > 0
                                spacing: 8
                                Label {
                                    text: qsTr("14d Restock Needed: %1 (~%2 %3)")
                                          .arg(inspectorWin.fmtInt(inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.buy14d : 0))
                                          .arg(inspectorWin.fmtInt(inspectorWin.dataMap.burn ? inspectorWin.dataMap.burn.restockCost : 0))
                                          .arg(inspectorWin.dataMap.currency || "AIC")
                                    font.pixelSize: 11; color: theme.accent
                                }
                                ApexButton {
                                    compact: true; primary: true
                                    text: qsTr("+ ADD 14d TO TRIP")
                                    onClicked: inspectorShopPopup.openFor(
                                                   inspectorWin.dataMap.ticker,
                                                   Number(inspectorWin.dataMap.burn.buy14d),
                                                   "BURN", 0)
                                }
                            }
                        }
                    }

                    // Holdings Across Storages
                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: holdCol.implicitHeight + 40
                        cmd: "INV"
                        title: qsTr("Your Live Holdings")
                        metaText: qsTr("%1 total").arg(inspectorWin.fmtInt(inspectorWin.dataMap.totalOwned))

                        ColumnLayout {
                            id: holdCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 4
                            Repeater {
                                model: inspectorWin.dataMap.holdings || []
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Label { Layout.fillWidth: true; text: modelData.location; font.pixelSize: 11; color: theme.foreground }
                                    Label { text: inspectorWin.fmtInt(modelData.qty); font.pixelSize: 11; font.bold: true; color: theme.accent }
                                    Label {
                                        Layout.preferredWidth: 100
                                        text: inspectorWin.fmtInt(modelData.value) + " " + (inspectorWin.dataMap.currency || "AIC")
                                        font.pixelSize: 10; color: theme.muted; horizontalAlignment: Text.AlignRight
                                    }
                                }
                            }
                            Label {
                                visible: (inspectorWin.dataMap.holdings || []).length === 0
                                text: qsTr("None currently stored across your bases, warehouses, or ships.")
                                font.pixelSize: 10; color: theme.muted
                            }
                        }
                    }

                    // Produced By Recipes
                    ApexTile {
                        visible: (inspectorWin.dataMap.producedBy || []).length > 0
                        Layout.fillWidth: true
                        implicitHeight: prodByCol.implicitHeight + 40
                        cmd: "PROD"
                        title: qsTr("Produced By (click any building or material chip to drill in)")

                        ColumnLayout {
                            id: prodByCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 8
                            spacing: 5
                            Repeater {
                                model: inspectorWin.dataMap.producedBy || []
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: 8
                                    TickerChip { ticker: modelData.building; category: "building"; tileSize: 32 }
                                    RecipeChips { inputs: modelData.inputs; outputs: modelData.outputs; tileSize: 32 }
                                    Item { Layout.fillWidth: true }
                                    Label { text: inspectorWin.fmtDec(modelData.hours, 1) + "h"; font.pixelSize: 10; color: theme.muted }
                                }
                            }
                        }
                    }

                    // Consumed By Recipes
                    ApexTile {
                        visible: (inspectorWin.dataMap.consumedBy || []).length > 0
                        Layout.fillWidth: true
                        implicitHeight: consByCol.implicitHeight + 40
                        cmd: "USED"
                        title: qsTr("Used As Input In")

                        ColumnLayout {
                            id: consByCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 8
                            spacing: 5
                            Repeater {
                                model: inspectorWin.dataMap.consumedBy || []
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: 8
                                    TickerChip { ticker: modelData.building; category: "building"; tileSize: 32 }
                                    RecipeChips { inputs: modelData.inputs; outputs: modelData.outputs; tileSize: 32 }
                                    Item { Layout.fillWidth: true }
                                    Label { text: inspectorWin.fmtDec(modelData.hours, 1) + "h"; font.pixelSize: 10; color: theme.muted }
                                }
                            }
                        }
                    }
                }

                // =============================================================
                // 3. BUILDING INSPECTOR BUFFER (BLD)
                // =============================================================
                ColumnLayout {
                    visible: inspectorWin.kind === "BLD"
                    Layout.fillWidth: true
                    spacing: 8

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: bldTopRow.implicitHeight + 18
                        color: theme.surface
                        border.width: 1; border.color: theme.border
                        RowLayout {
                            id: bldTopRow
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 9
                            spacing: 10
                            TickerChip { ticker: inspectorWin.dataMap.ticker || ""; category: "building"; tileSize: 48; clickable: false }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Label {
                                    text: (inspectorWin.dataMap.ticker || "") + " — " + (inspectorWin.dataMap.name || "")
                                    font.pixelSize: 13; font.bold: true; color: "#f0f3f6"
                                }
                                Label {
                                    text: qsTr("Area: %1  ·  Industry: %2  ·  Workforce: %3")
                                          .arg(inspectorWin.dataMap.area || 0)
                                          .arg(inspectorWin.dataMap.expertise || "")
                                          .arg(inspectorWin.dataMap.workforce || "")
                                    font.pixelSize: 10; color: theme.cyan; wrapMode: Text.Wrap
                                }
                                Label {
                                    text: qsTr("Base CapEx: %1 %2  ·  180d Repair: %3 %2/d  ·  Built on Live Bases: %4")
                                          .arg(inspectorWin.fmtInt(inspectorWin.dataMap.capEx))
                                          .arg(inspectorWin.dataMap.currency || "AIC")
                                          .arg(inspectorWin.fmtInt(inspectorWin.dataMap.repairPerDay))
                                          .arg(inspectorWin.dataMap.liveCount || 0)
                                    font.pixelSize: 10; color: theme.accent; wrapMode: Text.Wrap
                                }
                            }
                        }
                    }

                    // Live Condition & Repairs (if built)
                    ApexTile {
                        visible: Number(inspectorWin.dataMap.liveCount || 0) > 0
                        Layout.fillWidth: true
                        implicitHeight: bldRepCol.implicitHeight + 40
                        cmd: "REP"
                        title: qsTr("Live Base Condition & Repairs")
                        metaText: qsTr("Lowest %1% · Due in %2d")
                                  .arg(inspectorWin.fmtDec(inspectorWin.dataMap.lowestCondPct, 1))
                                  .arg(Number(inspectorWin.dataMap.dueInDays || 999) > 365 ? "—" : String(inspectorWin.dataMap.dueInDays))
                        metaColor: Number(inspectorWin.dataMap.lowestCondPct || 100) <= 80 ? theme.red : theme.green

                        ColumnLayout {
                            id: bldRepCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6
                            Flow {
                                visible: (inspectorWin.dataMap.repairMats || []).length > 0
                                Layout.fillWidth: true
                                spacing: 6
                                Repeater {
                                    model: inspectorWin.dataMap.repairMats || []
                                    delegate: TickerChip {
                                        required property var modelData
                                        ticker: modelData.ticker; amount: Number(modelData.amount || 0); tileSize: 34
                                    }
                                }
                            }
                            Label {
                                visible: (inspectorWin.dataMap.repairMats || []).length === 0
                                text: qsTr("All instances are in healthy condition — no repair mats needed right now.")
                                font.pixelSize: 10; color: theme.muted
                            }
                        }
                    }

                    // Base Construction Materials
                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: bldCostCol.implicitHeight + 40
                        cmd: "MATS"
                        title: qsTr("Construction Materials (Base Prefabs)")
                        metaText: inspectorWin.fmtInt(inspectorWin.dataMap.capEx) + " " + (inspectorWin.dataMap.currency || "AIC")

                        ColumnLayout {
                            id: bldCostCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6
                            Flow {
                                Layout.fillWidth: true
                                spacing: 6
                                Repeater {
                                    model: inspectorWin.dataMap.costs || []
                                    delegate: TickerChip {
                                        required property var modelData
                                        ticker: modelData.ticker; amount: Number(modelData.amount || 0); tileSize: 36
                                    }
                                }
                            }
                        }
                    }

                    // Building Recipes
                    ApexTile {
                        visible: (inspectorWin.dataMap.recipes || []).length > 0
                        Layout.fillWidth: true
                        implicitHeight: bldRecCol.implicitHeight + 40
                        cmd: "REC"
                        title: qsTr("Production Recipes")

                        ColumnLayout {
                            id: bldRecCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 8
                            spacing: 5
                            Repeater {
                                model: inspectorWin.dataMap.recipes || []
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: 8
                                    RecipeChips { inputs: modelData.inputs; outputs: modelData.outputs; tileSize: 32 }
                                    Item { Layout.fillWidth: true }
                                    Label { text: inspectorWin.fmtDec(modelData.hours, 1) + "h"; font.pixelSize: 10; color: theme.muted }
                                }
                            }
                        }
                    }
                }

                // =============================================================
                // 4. SHIP INSPECTOR BUFFER (SHP)
                // =============================================================
                ColumnLayout {
                    visible: inspectorWin.kind === "SHP"
                    Layout.fillWidth: true
                    spacing: 8

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: shpTopCol.implicitHeight + 18
                        color: theme.surface
                        border.width: 1; border.color: theme.border
                        ColumnLayout {
                            id: shpTopCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: (inspectorWin.dataMap.name || "") + " (" + (inspectorWin.dataMap.registration || "") + ")"
                                    font.pixelSize: 13; font.bold: true; color: "#f0f3f6"
                                }
                                Item { Layout.fillWidth: true }
                                Label {
                                    text: inspectorWin.dataMap.status || ""
                                    font.pixelSize: 10; font.bold: true
                                    color: inspectorWin.dataMap.status === "IN FLIGHT" ? theme.cyan : theme.green
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("Location: %1  ·  ETA: %2")
                                      .arg(inspectorWin.dataMap.location || "—")
                                      .arg(inspectorWin.dataMap.eta || "—")
                                font.pixelSize: 11; color: theme.foreground; wrapMode: Text.Wrap
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 14
                                Label { text: qsTr("STL Fuel (SF): %1").arg(inspectorWin.fmtInt(inspectorWin.dataMap.stlFuel)); font.pixelSize: 11; color: theme.accent }
                                Label {
                                    text: qsTr("FTL Fuel (FF): %1").arg(inspectorWin.fmtInt(inspectorWin.dataMap.ftlFuel))
                                    font.pixelSize: 11; font.bold: true
                                    color: Number(inspectorWin.dataMap.ftlFuel || 0) < 150 ? theme.red : theme.cyan
                                }
                                Label {
                                    text: qsTr("Condition: %1% (Age %2d · Due in %3d)")
                                          .arg(inspectorWin.fmtDec(inspectorWin.dataMap.conditionPct, 1))
                                          .arg(inspectorWin.dataMap.ageDays || 0)
                                          .arg(Number(inspectorWin.dataMap.dueInDays || 999) > 365 ? "—" : String(inspectorWin.dataMap.dueInDays))
                                    font.pixelSize: 11
                                    color: Number(inspectorWin.dataMap.conditionPct || 100) <= 80 ? theme.red : theme.green
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Label { text: qsTr("Local Nickname:"); font.pixelSize: 10; color: theme.muted }
                                ApexInput {
                                    id: shipAliasInput
                                    Layout.fillWidth: true
                                    placeholderText: qsTr("Optional local ship alias...")
                                    onAccepted: backend.setShipAlias(inspectorWin.dataMap.registration, text)
                                }
                                ApexButton {
                                    compact: true; primary: true
                                    text: qsTr("SAVE")
                                    onClicked: backend.setShipAlias(inspectorWin.dataMap.registration, shipAliasInput.text)
                                }
                            }
                        }
                    }

                    // Ship Cargo Hold
                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: shpCargoCol.implicitHeight + 40
                        cmd: "SHPI"
                        title: qsTr("Live Ship Cargo Hold")
                        metaText: qsTr("%1/%2 t · %3/%4 m³")
                                  .arg(inspectorWin.fmtDec(inspectorWin.dataMap.cargoWeight, 1))
                                  .arg(inspectorWin.fmtInt(inspectorWin.dataMap.weightCap))
                                  .arg(inspectorWin.fmtDec(inspectorWin.dataMap.cargoVolume, 1))
                                  .arg(inspectorWin.fmtInt(inspectorWin.dataMap.volumeCap))

                        ColumnLayout {
                            id: shpCargoCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6
                            Flow {
                                visible: (inspectorWin.dataMap.cargo || []).length > 0
                                Layout.fillWidth: true
                                spacing: 6
                                Repeater {
                                    model: inspectorWin.dataMap.cargo || []
                                    delegate: TickerChip {
                                        required property var modelData
                                        ticker: modelData.ticker; amount: Number(modelData.amount || 0); tileSize: 36
                                    }
                                }
                            }
                            Label {
                                visible: (inspectorWin.dataMap.cargo || []).length === 0
                                text: qsTr("Cargo hold is currently empty.")
                                font.pixelSize: 10; color: theme.muted
                            }
                        }
                    }

                    // Ship Repair Materials
                    ApexTile {
                        visible: (inspectorWin.dataMap.repairMats || []).length > 0
                        Layout.fillWidth: true
                        implicitHeight: shpRepCol.implicitHeight + 40
                        cmd: "REP"
                        title: qsTr("Pending Ship Repair Materials")

                        ColumnLayout {
                            id: shpRepCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6
                            Flow {
                                Layout.fillWidth: true
                                spacing: 6
                                Repeater {
                                    model: inspectorWin.dataMap.repairMats || []
                                    delegate: TickerChip {
                                        required property var modelData
                                        ticker: modelData.ticker; amount: Number(modelData.amount || 0); tileSize: 34
                                    }
                                }
                            }
                            ApexButton {
                                compact: true; primary: true
                                text: qsTr("+ ADD DUE REPAIRS TO 06. TRIP")
                                onClicked: backend.addRepairsToShopping(80.0)
                            }
                        }
                    }
                }

                // =============================================================
                // 5. PLANET INSPECTOR BUFFER (PLI)
                // =============================================================
                ColumnLayout {
                    visible: inspectorWin.kind === "PLI"
                    Layout.fillWidth: true
                    spacing: 8

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: pliTopCol.implicitHeight + 18
                        color: theme.surface
                        border.width: 1; border.color: theme.border
                        ColumnLayout {
                            id: pliTopCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: (inspectorWin.dataMap.name || "") + " (" + (inspectorWin.dataMap.naturalId || "") + ")"
                                    font.pixelSize: 13; font.bold: true; color: "#f0f3f6"
                                }
                                Item { Layout.fillWidth: true }
                                Label {
                                    text: Boolean(inspectorWin.dataMap.normalEnv) ? qsTr("NORMAL ENV") : qsTr("HARSH ENV")
                                    font.pixelSize: 10; font.bold: true
                                    color: Boolean(inspectorWin.dataMap.normalEnv) ? theme.green : theme.red
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("Jumps to %1: %2  ·  Surface: %3  ·  COGC: %4")
                                      .arg(inspectorWin.dataMap.exchange || "AI1")
                                      .arg(Number(inspectorWin.dataMap.jumps) >= 0 ? String(inspectorWin.dataMap.jumps) : "—")
                                      .arg(inspectorWin.dataMap.surface || "Rocky")
                                      .arg(inspectorWin.dataMap.cogc || "None")
                                font.pixelSize: 11; color: theme.cyan; wrapMode: Text.Wrap
                            }
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("Fertility: %1  ·  Gravity: %2g  ·  Temp: %3°C  ·  Pressure: %4 bar")
                                      .arg(Boolean(inspectorWin.dataMap.fertile) ? (inspectorWin.fmtDec(inspectorWin.dataMap.fertilityPct, 1) + "%") : qsTr("Infertile"))
                                      .arg(inspectorWin.fmtDec(inspectorWin.dataMap.gravity, 2))
                                      .arg(inspectorWin.fmtDec(inspectorWin.dataMap.temperature, 1))
                                      .arg(inspectorWin.fmtDec(inspectorWin.dataMap.pressure, 2))
                                font.pixelSize: 11; color: theme.foreground; wrapMode: Text.Wrap
                            }
                            Label {
                                visible: Boolean(inspectorWin.dataMap.hasLiveBase)
                                text: qsTr("Active Live Base Settled Here (%1 / 500 Area used)").arg(inspectorWin.dataMap.liveArea || 0)
                                font.pixelSize: 10; font.bold: true; color: theme.green
                            }
                        }
                    }

                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: pliResCol.implicitHeight + 40
                        cmd: "RES"
                        title: qsTr("Resource Deposits")

                        ColumnLayout {
                            id: pliResCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6
                            Flow {
                                visible: (inspectorWin.dataMap.resources || []).length > 0
                                Layout.fillWidth: true
                                spacing: 10
                                Repeater {
                                    model: inspectorWin.dataMap.resources || []
                                    delegate: RowLayout {
                                        required property var modelData
                                        spacing: 6
                                        TickerChip { ticker: modelData.ticker; tileSize: 34 }
                                        ColumnLayout {
                                            spacing: 0
                                            Label { text: inspectorWin.fmtDec(modelData.pct, 1) + "%"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                                            Label { text: modelData.type || ""; font.pixelSize: 9; color: theme.muted }
                                        }
                                    }
                                }
                            }
                            Label {
                                visible: (inspectorWin.dataMap.resources || []).length === 0
                                text: qsTr("No extractable deposits listed.")
                                font.pixelSize: 10; color: theme.muted
                            }
                        }
                    }

                    ApexTile {
                        Layout.fillWidth: true
                        implicitHeight: pliEnvCol.implicitHeight + 40
                        cmd: "ENV"
                        title: qsTr("Environmental Extra Build Materials")

                        ColumnLayout {
                            id: pliEnvCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6
                            Flow {
                                visible: (inspectorWin.dataMap.envMats || []).length > 0
                                Layout.fillWidth: true
                                spacing: 6
                                Repeater {
                                    model: inspectorWin.dataMap.envMats || []
                                    delegate: TickerChip {
                                        required property var modelData
                                        ticker: modelData.ticker; amount: Number(modelData.amount || 0); tileSize: 34
                                    }
                                }
                            }
                            Label {
                                visible: (inspectorWin.dataMap.envMats || []).length === 0
                                text: qsTr("Normal Environment — zero extra environmental build materials required!")
                                font.pixelSize: 11; color: theme.green
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        ApexButton {
                            primary: true
                            text: qsTr("+ CREATE BASE PLAN ON %1").arg(inspectorWin.dataMap.naturalId || "")
                            onClicked: {
                                backend.createPlan(inspectorWin.dataMap.name + " Plan", inspectorWin.dataMap.naturalId)
                                inspectorWin.requestPlanCreated()
                            }
                        }
                        ApexButton {
                            text: qsTr("OPEN IN 04. FINDER ↗")
                            onClicked: backend.navigateTo("FINDER", inspectorWin.dataMap.naturalId)
                        }
                        Item { Layout.fillWidth: true }
                    }
                }
            }
        }
    }

    ShoppingQtyPopup {
        id: inspectorShopPopup
        parent: inspectorWin.contentItem
    }

    FramelessEdges {
        targetWindow: inspectorWin
        borderColor: inspectorWin.kind === "CONTD" ? theme.cyan : theme.border
    }
}
