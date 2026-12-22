import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1360
    height: 840
    minimumWidth: 960
    minimumHeight: 600
    visible: true
    title: typeof appWindowTitle !== "undefined" ? appWindowTitle : "PRUN OPS // APEX"
    color: theme.background

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft
    property int currentView: 0
    readonly property bool typing: dialogs.anyOpen || shopQtyPopup.opened || walkthrough.modalOpen || walkthrough.tourActive || (activeFocusItem !== null && activeFocusItem instanceof TextInput)
    property var dirtyTabs: ({})
    property bool readyForTabFlash: false
    property string lastTripSig: ""

    function tripListSignature() {
        const h = backend.haulItems || []
        const s = backend.shoppingItems || []
        let sig = "H:" + h.length + ":"
        for (let i = 0; i < h.length; ++i)
            sig += (h[i].ticker || "") + "=" + Math.round(Number(h[i].qty || 0)) + ","
        sig += "|S:" + s.length + ":"
        for (let j = 0; j < s.length; ++j)
            sig += (s[j].ticker || "") + "=" + Math.round(Number(s[j].qty || 0)) + ","
        return sig
    }

    function markTabDirty(idx) {
        if (!readyForTabFlash || idx !== 5 || win.currentView === idx || backend.syncing)
            return
        const next = Object.assign({}, dirtyTabs)
        next[idx] = true
        dirtyTabs = next
    }

    function clearTabDirty(idx) {
        if (!dirtyTabs[idx])
            return
        const next = Object.assign({}, dirtyTabs)
        delete next[idx]
        dirtyTabs = next
    }

    onCurrentViewChanged: clearTabDirty(currentView)

    Timer {
        id: flashEnableTimer
        interval: 250
        repeat: false
        onTriggered: {
            win.lastTripSig = win.tripListSignature()
            win.readyForTabFlash = true
        }
    }

    Connections {
        target: backend
        function onHaulChanged() {
            const nextSig = win.tripListSignature()
            if (win.readyForTabFlash && !backend.syncing && win.lastTripSig.length > 0 && nextSig !== win.lastTripSig) {
                win.markTabDirty(5)
            }
            win.lastTripSig = nextSig
        }
        function onSyncChanged() {
            if (!backend.syncing)
                win.lastTripSig = win.tripListSignature()
        }
        function onDemoModeChanged() {
            win.dirtyTabs = ({})
            win.readyForTabFlash = false
            win.lastTripSig = ""
            flashEnableTimer.restart()
        }
        function onInspectRequested(kind, id) {
            if (!walkthrough.tourActive)
                inspectorWindow.loadEntity(kind, id, true)
        }
        function onNavigateRequested(page, query) {
            if (walkthrough.tourActive)
                return
            if (page === "OPS") {
                win.currentView = 0
            } else if (page === "PLAN") {
                win.currentView = 1
            } else if (page === "EMPIRE") {
                win.currentView = 2
            } else if (page === "FINDER") {
                win.currentView = 3
                planetFinderView.openPlanet(query)
            } else if (page === "MARKET") {
                win.currentView = 4
                marketRecipesView.openMaterial(query)
            } else if (page === "MARKET_BLD") {
                win.currentView = 4
                marketRecipesView.openBuilding(query)
            } else if (page === "TRIP") {
                win.currentView = 5
            }
            win.raise()
            win.requestActivate()
        }
        function onShopPickerRequested(ticker, suggestedQty, source, priority) {
            shopQtyPopup.openFor(ticker, suggestedQty, source, priority)
        }
    }

    Component.onCompleted: {
        flashEnableTimer.restart()
        if (backend.needsOnboarding && (typeof allowAutoOnboarding !== "undefined" && allowAutoOnboarding)) {
            walkthrough.openWelcome()
        }
    }

    Shortcut { sequence: "1"; enabled: !win.typing; onActivated: win.currentView = 0 }
    Shortcut { sequence: "2"; enabled: !win.typing; onActivated: win.currentView = 1 }
    Shortcut { sequence: "3"; enabled: !win.typing; onActivated: win.currentView = 2 }
    Shortcut { sequence: "4"; enabled: !win.typing; onActivated: win.currentView = 3 }
    Shortcut { sequence: "5"; enabled: !win.typing; onActivated: win.currentView = 4 }
    Shortcut { sequence: "6"; enabled: !win.typing; onActivated: win.currentView = 5 }
    Shortcut { sequence: "R"; enabled: !win.typing; onActivated: backend.syncNow() }
    Shortcut {
        sequence: "/"
        enabled: !win.typing
        onActivated: {
            if (win.currentView === 3) planetFinderView.focusSearch()
            else if (win.currentView === 4) marketRecipesView.focusSearch()
            else if (win.currentView === 5) tripPlannerView.focusSearch()
        }
    }
    Shortcut { sequence: "N"; enabled: !win.typing; onActivated: dialogs.openNewPlan("") }
    Shortcut { sequence: "A"; enabled: !win.typing; onActivated: { backend.refreshGoalSuggestions(); dialogs.openAdvisor() } }
    Shortcut { sequence: ","; enabled: !win.typing; onActivated: dialogs.openSettings() }
    Shortcut { sequence: "?"; enabled: !win.typing; onActivated: helpWindow.toggle() }
    Shortcut {
        sequence: "Escape"
        enabled: !helpWindow.active && !inspectorWindow.active
        onActivated: {
            if (shopQtyPopup.opened) {
                shopQtyPopup.close()
            } else if (inspectorWindow.visible) {
                inspectorWindow.closeWindow()
            } else if (helpWindow.visible) {
                helpWindow.closeWindow()
            } else if (dialogs.anyOpen) {
                dialogs.closeAll()
            } else if (walkthrough.modalOpen) {
                walkthrough.closeTour(false)
            } else if (win.activeFocusItem && win.activeFocusItem instanceof TextInput) {
                win.activeFocusItem.focus = false
            }
        }
    }
    Shortcut { sequence: "Q"; enabled: !win.typing; onActivated: Qt.quit() }
    Shortcut { sequences: [StandardKey.Quit]; onActivated: Qt.quit() }

    Item {
        id: appRoot
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Exact APEX Top Chrome Bar (28px, #252629) — balanced horizontal rhythm
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 28
                color: theme.topBar

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 8

                    Image {
                        source: "qrc:/prunops.svg"
                        Layout.preferredWidth: 16
                        Layout.preferredHeight: 16
                        sourceSize: Qt.size(16, 16)
                    }

                    Label {
                        text: "SCRN:"
                        font.pixelSize: 10
                        color: theme.muted
                    }

                    // APEX Screen Tabs (01. OPS .. 06. TRIP)
                    RowLayout {
                        spacing: 2
                        Repeater {
                            model: [
                                { idx: 0, label: qsTr("01. OPS") },
                                { idx: 1, label: qsTr("02. PLAN") },
                                { idx: 2, label: qsTr("03. EMPIRE") },
                                { idx: 3, label: qsTr("04. FINDER") },
                                { idx: 4, label: qsTr("05. MARKET") },
                                { idx: 5, label: Number(backend.tripSummary.shopCount || 0) > 0
                                                 ? qsTr("06. TRIP (%1)").arg(backend.tripSummary.shopCount)
                                                 : qsTr("06. TRIP") }
                            ]
                            delegate: Rectangle {
                                id: screenTab
                                required property var modelData
                                objectName: "screenTab" + modelData.idx
                                readonly property bool active: win.currentView === modelData.idx
                                readonly property bool dirty: Boolean(win.dirtyTabs[modelData.idx]) && !active
                                implicitHeight: 26
                                implicitWidth: tabLbl.implicitWidth + 14
                                color: active ? "#2f3237" : (tabMouse.containsMouse ? "#2c2e32" : "transparent")

                                // Burp Suite-style subtle amber pulse when an unfocused tab has new updates
                                Rectangle {
                                    id: dirtyGlow
                                    visible: screenTab.dirty
                                    anchors.fill: parent
                                    color: theme.accent
                                    opacity: 0.28

                                    SequentialAnimation on opacity {
                                        running: screenTab.dirty
                                        loops: Animation.Infinite
                                        NumberAnimation { from: 0.14; to: 0.38; duration: 750; easing.type: Easing.InOutSine }
                                        NumberAnimation { from: 0.38; to: 0.14; duration: 750; easing.type: Easing.InOutSine }
                                    }
                                }

                                Rectangle {
                                    visible: screenTab.active || screenTab.dirty
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.bottom: parent.bottom
                                    height: 2
                                    color: theme.accent
                                    opacity: screenTab.active ? 1.0 : 0.85
                                }

                                Label {
                                    id: tabLbl
                                    anchors.centerIn: parent
                                    text: modelData.label
                                    font.pixelSize: 10
                                    font.bold: screenTab.active || screenTab.dirty
                                    color: screenTab.active ? "#ececec" : (screenTab.dirty ? theme.accent : "#9aa1a8")
                                }

                                MouseArea {
                                    id: tabMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    onClicked: win.currentView = modelData.idx
                                }
                            }
                        }
                    }

                    Rectangle { implicitWidth: 1; implicitHeight: 14; color: theme.border }

                    // Exchange & Sell controls grouped neatly beside screen tabs
                    Label { text: "CX:"; font.pixelSize: 10; color: theme.muted }
                    ApexSelect {
                        Layout.preferredWidth: 58
                        implicitHeight: 20
                        model: ["AI1", "CI1", "NC1", "IC1", "CI2", "NC2"]
                        currentIndex: Math.max(0, model.indexOf(backend.exchange))
                        onActivated: backend.exchange = currentText
                    }

                    Label { text: qsTr("SELL:"); font.pixelSize: 10; color: theme.muted }
                    ApexSelect {
                        Layout.preferredWidth: 58
                        implicitHeight: 20
                        model: ["Bid", "Ask", "Avg", "Mid"]
                        currentIndex: Math.max(0, model.indexOf(backend.sellMode))
                        onActivated: backend.sellMode = currentText
                    }

                    Item { Layout.fillWidth: true }

                    // Live Company Telemetry Summary Strip
                    Label {
                        text: backend.demoMode ? "DEMO" : (backend.settingsMap.companyCode || "—")
                        font.pixelSize: 10
                        font.bold: true
                        color: backend.demoMode ? theme.accent : theme.cyan
                    }
                    Label {
                        text: "·"
                        font.pixelSize: 10
                        color: theme.muted
                    }
                    Label {
                        text: Math.round(Number(backend.kpis.spendableAic || 0)).toLocaleString(Qt.locale(), 'f', 0) + " " + backend.currencyCode
                        font.pixelSize: 10
                        font.bold: true
                        color: theme.accent
                    }
                    Label {
                        text: "·"
                        font.pixelSize: 10
                        color: theme.muted
                    }
                    Label {
                        text: {
                            const n = Math.round(Number(backend.kpis.dailyCashflow || 0))
                            return (n >= 0 ? "+" : "") + n.toLocaleString(Qt.locale(), 'f', 0) + "/d"
                        }
                        font.pixelSize: 10
                        font.bold: true
                        color: Number(backend.kpis.dailyCashflow || 0) >= 0 ? theme.green : theme.red
                    }

                    Rectangle { implicitWidth: 1; implicitHeight: 14; color: theme.border }

                    ApexButton {
                        objectName: "syncButton"
                        primary: true
                        enabled: !backend.syncing
                        text: backend.syncing ? qsTr("SYNCING") : qsTr("SYNC")
                        onClicked: backend.syncNow()
                    }

                    ApexButton {
                        objectName: "topSetBtn"
                        text: qsTr("SET")
                        onClicked: dialogs.openSettings()
                    }

                    ApexButton {
                        text: qsTr("TOUR")
                        onClicked: walkthrough.openWelcome()
                    }

                    ApexButton {
                        objectName: "helpButton"
                        text: qsTr("HELP")
                        onClicked: helpWindow.open()
                    }
                }
            }

            // Unmistakable Amber Demo Mode Banner (only visible in Demo Mode)
            Rectangle {
                visible: backend.demoMode
                Layout.fillWidth: true
                implicitHeight: 24
                color: "#3d2e11"

                Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.accent }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 8

                    Label {
                        text: qsTr("DEMO MODE")
                        font.pixelSize: 10; font.bold: true; color: theme.accent
                    }
                    Label {
                        Layout.fillWidth: true
                        text: backend.hasSavedLiveState
                              ? qsTr("Demo sandbox active — your live game state is safely saved and will restore when you exit.")
                              : qsTr("Exploring sample company data (Demo Logistics Corp). Nothing is saved to disk.")
                        font.pixelSize: 10; color: "#e6d4ad"; elide: Text.ElideRight
                    }
                    ApexButton {
                        visible: !walkthrough.tourActive
                        compact: true
                        text: qsTr("RESUME TOUR")
                        onClicked: walkthrough.startTour(true, walkthrough.stepIndex)
                    }
                    ApexButton {
                        visible: !backend.hasSavedLiveState
                        compact: true
                        primary: true
                        text: qsTr("CONNECT FIO")
                        onClicked: walkthrough.openConnectStep()
                    }
                    ApexButton {
                        compact: true
                        primary: backend.hasSavedLiveState
                        text: backend.hasSavedLiveState ? qsTr("RESTORE LIVE GAME") : qsTr("EXIT DEMO")
                        onClicked: walkthrough.closeTour(true)
                    }
                }
            }

            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: "#141619" }

            // Main View Stack
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: win.currentView

                DashboardView {
                    id: dashboardView
                    objectName: "dashboardView"
                    onOpenTripPlanner: win.currentView = 5
                }

                BasePlannerView {
                    id: basePlannerView
                    objectName: "basePlannerView"
                    onRequestNewPlan: dialogs.openNewPlan("")
                }

                EmpireGoalsView {
                    objectName: "empireGoalsView"
                    onRequestEditGoal: function(g) { dialogs.openEditGoal(g) }
                    onRequestOpenAdvisor: dialogs.openAdvisor()
                }

                PlanetFinderView {
                    id: planetFinderView
                    objectName: "planetFinderView"
                    onPlanCreated: win.currentView = 1
                }

                MarketRecipesView {
                    id: marketRecipesView
                    objectName: "marketRecipesView"
                }

                TripPlannerView {
                    id: tripPlannerView
                    objectName: "tripPlannerView"
                }
            }

            // Authentic APEX Bottom Status Bar (20px, #1f1e1e)
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 20
                color: theme.bottomBar

                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: 1
                    color: "#2b2c2e"
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 12

                    Label {
                        text: "PRUN OPS"
                        font.pixelSize: 9
                        font.bold: true
                        color: theme.muted
                    }
                    Label {
                        text: backend.companyLabel
                        font.pixelSize: 9
                        color: "#777e85"
                    }
                    Label {
                        visible: backend.lastActionNotice.length > 0
                        text: "· " + backend.lastActionNotice
                        font.pixelSize: 9
                        font.bold: true
                        color: theme.cyan
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: backend.syncStatus
                        font.pixelSize: 9
                        color: theme.muted
                    }
                    Label {
                        text: "v. 0.1.4"
                        font.pixelSize: 9
                        color: "#666b70"
                    }
                }
            }
        }

        AppDialogs {
            id: dialogs
            rightToLeft: win.rightToLeft
            onRequestLaunchTour: walkthrough.openWelcome()
        }

        ShoppingQtyPopup {
            id: shopQtyPopup
        }

        HelpWindow {
            id: helpWindow
            rightToLeft: win.rightToLeft
            onRequestLaunchTour: walkthrough.openWelcome()
        }

        InspectorWindow {
            id: inspectorWindow
            rightToLeft: win.rightToLeft
            onRequestEditGoal: function(g) {
                win.raise()
                win.requestActivate()
                dialogs.openEditGoal(g)
            }
            onRequestPlanCreated: {
                win.currentView = 1
                win.raise()
                win.requestActivate()
            }
        }

        WalkthroughOverlay {
            id: walkthrough
            targetRoot: appRoot
            currentViewIndex: win.currentView
            opsView: dashboardView
            planView: basePlannerView
            finderView: planetFinderView
            marketView: marketRecipesView
            rightToLeft: win.rightToLeft
            onRequestView: function(idx) { win.currentView = idx }
            onRequestOpenSettings: dialogs.openSettings()
        }
    }
}
