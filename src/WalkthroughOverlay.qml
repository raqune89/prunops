import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Prosperous Universe APEX-style Two-Phase Spotlight Walkthrough:
// - Phase 1 (Overview 1-6): Non-interactive tour of every screen with clear, concise explanations
// - Phase 2 (Scenario 1-10): Guided hands-on mission in Demo Mode with live task completion gates
// - Strict interaction lock: ONLY the intended spotlight target (and the tutorial box) can be clicked
// - Collision-free placement: auto-positions cleanly without covering demonstrated sections
// - Draggable header: user can freely move the tutorial box anywhere in the window
Item {
    id: root
    anchors.fill: parent

    property Item targetRoot: null
    property int currentViewIndex: 0
    property var opsView: null
    property var planView: null
    property var finderView: null
    property var marketView: null
    property var tripView: null
    property bool rightToLeft: false
    property bool tourActive: false
    property int stepIndex: 0
    readonly property bool modalOpen: welcomePopup.opened
    signal requestView(int viewIdx)
    signal requestOpenSettings()

    // Baseline counters for reactive task detection
    property int stepStartGoalCount: 0
    property int stepStartShopCount: 0
    property int stepStartFlightJumps: 0
    property int stepStartStopActions: 0
    property bool stepCompletedFlag: false
    property bool userDragged: false
    property int preTourView: 0
    readonly property bool hasLiveUser: !backend.demoMode && (backend.hasApiKey || backend.plansList.length > 0)

    // Live spotlight hole geometry (in root coordinates)
    property bool hasTarget: false
    property real spotX: 0
    property real spotY: 0
    property real spotW: 0
    property real spotH: 0

    // Keep-clear geometry (section being demonstrated or updating — card avoids overlapping it!)
    property bool hasKeepClear: false
    property real clearX: 0
    property real clearY: 0
    property real clearW: 0
    property real clearH: 0

    property string cardPlacement: "center" // "below", "above", "right", "left", "free", "center"

    readonly property var steps: [
        // 0: Inline Read-Only FIO Connect
        {
            phase: "SETUP",
            badge: "SETUP",
            title: qsTr("Connect Read-Only FIO (or Start Tour)"),
            view: 0,
            target: "",
            keepClear: "",
            preferPos: "center",
            overview: false,
            interactive: false,
            needsDemo: false,
            taskKey: "",
            taskText: "",
            doneText: "",
            autoAdvance: false,
            body: qsTr("PrUn Ops reads your live bases, inventory, ships, and CX prices from the community FIO API — 100% read-only (it never asks for your PrUn password).\n\n1. Install the FIO browser extension (or Refined PrUn) and log into APEX.\n2. In FIO Account → API Keys, create a key with Allow Writes UNCHECKED.\n3. Enter your credentials below to go live immediately, or launch the guided tutorial first!")
        },

        // =====================================================================
        // PHASE 1: BRIEF NON-INTERACTIVE SCREEN OVERVIEW (7 STEPS)
        // =====================================================================
        {
            phase: "OVERVIEW",
            badge: "OVERVIEW 1 / 7",
            title: qsTr("01. OPS — Daily Operations Dashboard"),
            view: 0,
            target: "screenTab0",
            keepClear: "screenTab0",
            preferPos: "bottom-right",
            overview: true,
            interactive: false,
            needsDemo: true,
            taskKey: "",
            taskText: "",
            doneText: "",
            autoAdvance: false,
            body: qsTr("Your daily check-in screen. Use 01. OPS to monitor workforce & queued production burn (XIT BURN), fleet fuel & flight ETAs, automated building/ship repair alerts, quick surplus packing, and live base/ship inventories.")
        },
        {
            phase: "OVERVIEW",
            badge: "OVERVIEW 2 / 7",
            title: qsTr("02. PLAN — Base Simulator & Expansion"),
            view: 1,
            target: "screenTab1",
            keepClear: "screenTab1",
            preferPos: "bottom-right",
            overview: true,
            interactive: false,
            needsDemo: true,
            taskKey: "",
            taskText: "",
            doneText: "",
            autoAdvance: false,
            body: qsTr("Your built-in PRUNplanner replacement. Use 02. PLAN to design bases, auto-sync real running recipes from FIO, clone safe what-if expansion drafts, calculate net prefab shopping lists, and compare marginal ROI.")
        },
        {
            phase: "OVERVIEW",
            badge: "OVERVIEW 3 / 7",
            title: qsTr("03. EMPIRE — Multi-Base Rollup & Goals"),
            view: 2,
            target: "screenTab2",
            keepClear: "screenTab2",
            preferPos: "bottom-right",
            overview: true,
            interactive: false,
            needsDemo: true,
            taskKey: "",
            taskText: "",
            doneText: "",
            autoAdvance: false,
            body: qsTr("Your strategic overview. Use 03. EMPIRE to see combined material exports/imports across all active bases (EMP IO), auto-assess live expansion goals with a completed archive, and log your daily net-worth growth.")
        },
        {
            phase: "OVERVIEW",
            badge: "OVERVIEW 4 / 7",
            title: qsTr("04. FINDER — Galaxy Planet Scout"),
            view: 3,
            target: "screenTab3",
            keepClear: "screenTab3",
            preferPos: "bottom-right",
            overview: true,
            interactive: false,
            needsDemo: true,
            taskKey: "",
            taskText: "",
            doneText: "",
            autoAdvance: false,
            body: qsTr("Your expansion scout. Use 04. FINDER to search all 4,576 planets by resource deposits, fertility, normal environment, active COGC, and exact BFS jump distance from your CX — then create a Base Plan in one click.")
        },
        {
            phase: "OVERVIEW",
            badge: "OVERVIEW 5 / 7",
            title: qsTr("05. MARKET — Profit Leaderboard & CX Browser"),
            view: 4,
            target: "screenTab4",
            keepClear: "screenTab4",
            preferPos: "bottom-right",
            overview: true,
            interactive: false,
            needsDemo: true,
            taskKey: "",
            taskText: "",
            doneText: "",
            autoAdvance: false,
            body: qsTr("Your market research desk. Use 05. MARKET to rank all 404 recipes by Net Profit per Area (after workforce & 180d repairs), or browse live CX Ask/Bid/Spread and send materials straight to your trip shopping list.")
        },
        {
            phase: "OVERVIEW",
            badge: "OVERVIEW 6 / 7",
            title: qsTr("06. TRIP — Round-Trip Haul & Shopping"),
            view: 5,
            tripSubTab: 0,
            target: "screenTab5",
            keepClear: "screenTab5",
            preferPos: "bottom-right",
            overview: true,
            interactive: false,
            needsDemo: true,
            taskKey: "",
            taskText: "",
            doneText: "",
            autoAdvance: false,
            body: qsTr("Your fast daily logistics view. Use CX Quick Trip to pair outbound sales with return shopping — outbound exports raise your Buying Power at the CX, hold & cash limits are checked automatically, and TRIP VERDICT flags when a run is worth the fuel.")
        },
        {
            phase: "OVERVIEW",
            badge: "OVERVIEW 7 / 7",
            title: qsTr("06. TRIP — Flight Planner & Galaxy Map"),
            view: 5,
            tripSubTab: 1,
            target: "tripFlightTabBtn",
            keepClear: "flightMapArea",
            preferPos: "bottom-left",
            overview: true,
            interactive: false,
            needsDemo: true,
            taskKey: "",
            taskText: "",
            doneText: "",
            autoAdvance: false,
            body: qsTr("Your multi-stop logistics & star-map planner! Here you see Demo Logistics Corp's 5-stop 'Antares Multi-Stop Run' plotted as curved, color-coded legs on the zoomable Galaxy Map.\n\n• Live FIO ships & presets (hold t/m³, SF & FF tanks)\n• ⚡ OPTIMIZE ROUTE to minimize fuel or jumps\n• Per-stop LOAD/UNLOAD/BUY/SELL/REFUEL manifests & + CONTRACT import\n• FOCUS LEG clarity mode with Bezier chevrons & system zoom-in\n\nOverview complete! Next, let's walk through a hands-on scenario including optimizing and fueling this flight.")
        },

        // =====================================================================
        // PHASE 2: GUIDED SIMULATED SCENARIO (INTERACTIVE HANDS-ON FLOW)
        // =====================================================================
        {
            phase: "SCENARIO",
            badge: "SCENARIO 1 / 14",
            title: qsTr("Check Degraded Buildings (Repairs)"),
            view: 0,
            target: "opsRepairsTabBtn",
            keepClear: "opsProdRepairsTile",
            preferPos: "left",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "open_repairs",
            taskText: qsTr("Click the glowing red REPAIRS (1 DUE) tab on the right."),
            doneText: qsTr("You can now see your 77% Farm and its exact repair mats on the right. Click NEXT → to check your consumable burn."),
            autoAdvance: false,
            body: qsTr("Scenario: You just logged in to check on Demo Logistics Corp's Harmonia base.\n\nPrUn Ops monitors every building and ship automatically. Repairing above 85% wastes credits due to material rounding — waiting until ≤80% is optimal, so anything ≤80% alerts in red.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 2 / 14",
            title: qsTr("Queue Low Consumables (COF)"),
            view: 0,
            target: "opsBurnCofRow",
            keepClear: "opsBurnTile",
            preferPos: "right",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "add_cof",
            taskText: qsTr("Click '+' on the highlighted COF row, then confirm in the shopping popup."),
            doneText: qsTr("COF is queued! Look at 06. TRIP in the top bar — it's pulsing amber to tell you that screen just updated. Click NEXT →."),
            autoAdvance: false,
            body: qsTr("Next, check XIT BURN on the left. It merges workforce consumption (WF) with your live queued production inputs (PROD) so you never run dry.\n\nCOF only has 6.0 days left (RESTOCK!). Queue 14 days of COF for your next CX run.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 3 / 14",
            title: qsTr("Pack Safe Surplus Exports"),
            view: 0,
            target: "opsPackSurplusBtn",
            keepClear: "opsHaulTile",
            preferPos: "above",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "pack_surplus",
            taskText: qsTr("Click PACK SURPLUS to load all safe-to-sell goods into your haul."),
            doneText: qsTr("Exports loaded! Notice how only surplus above your 7d WF + Queue reserve was packed. Click NEXT → to follow the flashing tab."),
            autoAdvance: false,
            body: qsTr("Never fly to the CX empty! Safe Sell calculates how much finished output you can export without starving your workforce or queued production orders.\n\nPack your safe surplus now to fund your return shopping at the CX.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 4 / 14",
            title: qsTr("Open the Flashing 06. TRIP Tab"),
            view: 0,
            target: "screenTab5",
            keepClear: "screenTab5",
            preferPos: "below",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "open_trip_tab",
            taskText: qsTr("Click the amber-pulsing 06. TRIP tab at the top to review your round trip."),
            doneText: qsTr("Opening 06. TRIP..."),
            autoAdvance: true,
            body: qsTr("Whenever an unfocused screen changes in the background (like adding COF or packing exports), its tab subtly pulses amber until you view it.\n\nClick the pulsing 06. TRIP tab now to see everything you just queued.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 5 / 14",
            title: qsTr("Add Repair Mats & Check Verdict"),
            view: 5,
            tripSubTab: 0,
            target: "tripAddRepairsBtn",
            keepClear: "tripRightTile",
            preferPos: "bottom-left",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "trip_add_repairs",
            taskText: qsTr("Click '+ REPAIRS (1)' to add the missing mats for that 77% Farm."),
            doneText: qsTr("Repair mats added! Your Buying Power at AI1 covers the whole return list and TRIP VERDICT shows the run is WORTH IT. Click NEXT → to plot it on the Galaxy Map."),
            autoAdvance: false,
            body: qsTr("Your packed exports (left) and COF restock (right) are already here! Selling exports boosts your Buying Power at AI1.\n\nPull in the repair materials for the degraded Farm from Step 1 (and remember: FIT BUDGET & HOLD trims a shopping list anytime it exceeds cash or 500t/500m³).")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 6 / 14",
            title: qsTr("Convert Quick Trip to a Flight Plan"),
            view: 5,
            tripSubTab: 0,
            target: "tripOpenFlightPlannerBtn",
            keepClear: "flightPlannerWorkspace",
            preferPos: "bottom-left",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "open_flight_planner",
            taskText: qsTr("Click '→ OPEN IN FLIGHT PLANNER' to convert this round-trip into a 3-stop flight."),
            doneText: qsTr("Converted! Your Quick Trip is now a multi-leg itinerary on the Galaxy Map. Click NEXT → to optimize a complex 5-stop run."),
            autoAdvance: false,
            body: qsTr("Whenever a simple Base ↔ CX run grows extra stops — like a second base, warehouse pickup, or contract delivery — one click converts it into an editable multi-leg flight with zero re-entry.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 7 / 14",
            title: qsTr("Optimize a Multi-Stop Route"),
            view: 5,
            tripSubTab: 1,
            demoFlightIndex: 0,
            target: "flightOptimizeBtn",
            keepClear: "flightMapArea",
            preferPos: "right",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "optimize_demo_route",
            taskText: qsTr("Click '⚡ OPTIMIZE ROUTE', inspect the before/after savings preview, then click 'APPLY OPTIMAL ORDER'."),
            doneText: qsTr("Optimized! Backtracking is gone — jumps & FF fuel dropped cleanly while keeping every pickup before its drop-off. You can still tweak any stop with ↑ / ↓ afterwards. Click NEXT →."),
            autoAdvance: false,
            body: qsTr("We switched to 'Antares Multi-Stop Run' — a deliberately scrambled 5-stop loop across Harmonia, Deimos, Boreas, and AI1.\n\n⚡ OPTIMIZE ROUTE lets you lock a Start & End (or Return to Start), pick MIN FUEL or MIN JUMPS, and automatically keeps every LOAD/BUY before its matching UNLOAD/SELL.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 8 / 14",
            title: qsTr("Fix Short Fuel & Stop Manifests"),
            view: 5,
            tripSubTab: 1,
            demoFlightIndex: 0,
            target: "flightFillFuelBtn",
            keepClear: "flightKpiRow",
            preferPos: "above",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "flight_fill_fuel",
            taskText: qsTr("Click '+ FILL NEEDED FUEL' on Stop #1 to add the exact FF needed and clear the red BLOCKED alert."),
            doneText: qsTr("Fuel topped up — check the top Flight Status KPI! Notice how '+ CONTRACT' also imports shipping contracts, base stores warn if you're short on stock, and '→ DROP' pairs cargo to the next stop. Click NEXT →."),
            autoAdvance: false,
            body: qsTr("Look at the top KPI bar: 'Antares Multi-Stop Run' is flagged BLOCKED because Demo Runner I only has 95 FF in its tank.\n\nEach stop's MANIFEST schedules LOAD, UNLOAD, BUY, SELL, and REFUEL actions, while '+ FILL NEEDED FUEL' calculates the exact SF/FF required for all remaining legs.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 9 / 14",
            title: qsTr("Explore Focus Leg & Galaxy Map"),
            view: 5,
            tripSubTab: 1,
            demoFlightIndex: 0,
            target: "mapRunLegend",
            keepClear: "flightMapArea",
            preferPos: "above",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "inspect_flight_map",
            taskText: qsTr("Click 'FOCUS LEG' (to toggle ALL LEGS) or click 'L2: 2→3' in the RUN bar to spotlight a different leg."),
            doneText: qsTr("Nice! Curved Bezier arcs & dark-outlined chevrons show travel direction, hollow rings (○) mark pass-through jumps, and double-clicking any star system zooms into its planets to click '+ STOP'. Click NEXT →."),
            autoAdvance: false,
            body: qsTr("Multi-stop loops can get busy fast. FOCUS LEG mode highlights your selected leg while dimming the rest, and clicking any L# chip jumps straight to that stop's manifest.\n\nTry the RUN bar controls at the bottom-right of the map.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 10 / 14",
            title: qsTr("Test a Safe Expansion Draft"),
            view: 1,
            target: "planWave2Row",
            keepClear: "planPlansTile",
            preferPos: "bottom-right",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "select_wave2",
            taskText: qsTr("Click 'Demo Base - Wave 2 Draft' in the Base Plans list on the left."),
            doneText: qsTr("Loaded Wave 2 Draft! Look at the top KPIs: Net Profit/Day jumps from ~16k to ~23k without touching your live ● base. Click NEXT →."),
            autoAdvance: false,
            body: qsTr("With today's CX trip planned, let's test expanding Harmonia on 02. PLAN.\n\nKeep your live base marked ● (Include in Empire Rollup) and CLONE it into drafts to safely test adding more buildings.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 11 / 14",
            title: qsTr("Inspect Expansion Shopping List"),
            view: 1,
            target: "planShoppingTabBtn",
            keepClear: "planSubTabBar",
            preferPos: "bottom-right",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "open_shopping",
            taskText: qsTr("Click the 'Shopping List' sub-tab to see net prefabs needed."),
            doneText: qsTr("Shopping List diffs your draft against your live base AND subtracts prefabs you already own — with '+ SEND ALL TO 06. TRIP'. Click NEXT →."),
            autoAdvance: false,
            body: qsTr("Before buying construction materials, check the exact net build cost.\n\nShopping List compares your selected draft against your live base and your warehouse stock so you never over-buy prefabs.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 12 / 14",
            title: qsTr("Auto-Assess Your Empire Roadmap"),
            view: 2,
            target: "empireAutoAssessBtn",
            keepClear: "empireGoalsTile",
            preferPos: "below",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "run_auto_assess",
            taskText: qsTr("Click AUTO-ASSESS (≤10) to generate prioritized live goals."),
            doneText: qsTr("Roadmap updated! Goals track your progress automatically on each sync, and ✓ ACK archives finished milestones to Completed. Click NEXT →."),
            autoAdvance: false,
            body: qsTr("On 03. EMPIRE, PrUn Ops can analyze your entire company state — burn, fuel reserves, due repairs, and unused plot area — to generate up to 10 concrete goals tailored to your bases.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 13 / 14",
            title: qsTr("Filter for Normal-Env Planets"),
            view: 3,
            target: "finderNormalEnvCheck",
            keepClear: "finderFilterTile",
            preferPos: "bottom-right",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "toggle_normal_env",
            taskText: qsTr("Check 'Normal Env' to hide harsh-environment planets."),
            doneText: qsTr("Filtered! Normal-environment planets require zero extra environmental build mats, saving huge early CapEx. Click NEXT →."),
            autoAdvance: false,
            body: qsTr("When you're ready for Base #2, click SYNC 4,576 PLANETS once (~2 MB local cache) on 04. FINDER to scout the entire galaxy.\n\nTry filtering out harsh-environment planets now.")
        },
        {
            phase: "SCENARIO",
            badge: "SCENARIO 14 / 14",
            title: qsTr("Browse Live CX Prices"),
            view: 4,
            target: "marketBrowserTabBtn",
            keepClear: "marketToolbar",
            preferPos: "bottom-right",
            overview: false,
            interactive: true,
            needsDemo: true,
            taskKey: "open_market_browser",
            taskText: qsTr("Click 'CX Market Browser' to inspect live Ask/Bid/Spread & quick-buy."),
            doneText: qsTr("Here you can inspect live spreads across every commodity and click + SHOP on any row to pick a custom or +1/+10/+100 amount for 06. TRIP! Click NEXT → to finish."),
            autoAdvance: false,
            body: qsTr("Finally, 05. MARKET ranks every recipe by Net Profit/Area (keep Liquid Only checked to filter out thin/stale listings).\n\nSwitch to the CX Market Browser tab to see live order-book prices.")
        },

        // Final Step: Launch
        {
            phase: "COMPLETE",
            badge: "COMPLETE",
            title: qsTr("Scenario Complete — Ready for Launch!"),
            view: 0,
            target: "",
            keepClear: "",
            preferPos: "center",
            overview: false,
            interactive: false,
            needsDemo: true,
            taskKey: "",
            taskText: "",
            doneText: "",
            autoAdvance: false,
            body: qsTr("You've completed the full PrUn Ops walkthrough!\n\nRemember: Demo Mode is 100% in-memory — nothing you clicked was saved to disk. Connect your Read-Only FIO key now to detect your CX exchange, import your real bases & live queues, and clear all demo data.\n\nYou can replay this tour anytime from Help → Interactive Guided Tour (or inside the HELP window).")
        }
    ]

    readonly property var currentStep: steps[Math.max(0, Math.min(stepIndex, steps.length - 1))]
    readonly property bool hasTask: (currentStep.taskKey || "").length > 0
    readonly property bool isOverview: Boolean(currentStep.overview)
    readonly property bool isLastOverview: isOverview && stepIndex + 1 < steps.length && steps[stepIndex + 1].phase === "SCENARIO"
    // True ONLY when the user should be allowed to click inside the spotlight hole
    readonly property bool holeInteractive: tourActive && hasTarget && Boolean(currentStep.interactive) && !currentTaskDone

    function firstScenarioStepIndex() {
        for (let i = 0; i < steps.length; ++i) {
            if (steps[i].phase === "SCENARIO")
                return i
        }
        return stepIndex
    }

    // Live reactive task completion check
    readonly property bool currentTaskDone: {
        if (!tourActive || !hasTask) return true
        if (stepCompletedFlag) return true
        const k = currentStep.taskKey
        if (k === "open_repairs")
            return opsView !== null && opsView.prodRepTab === 1
        if (k === "add_cof") {
            const list = backend.shoppingItems || []
            for (let i = 0; i < list.length; ++i) {
                if (list[i].ticker === "COF") return true
            }
            return false
        }
        if (k === "pack_surplus")
            return (backend.haulItems || []).length > 0
        if (k === "open_trip_tab")
            return root.currentViewIndex === 5
        if (k === "trip_add_repairs") {
            const list = backend.shoppingItems || []
            for (let i = 0; i < list.length; ++i) {
                if (list[i].source === "REPAIR") return true
            }
            return list.length !== stepStartShopCount
        }
        if (k === "open_flight_planner")
            return tripView !== null && tripView.subTabIndex === 1
        if (k === "optimize_demo_route")
            return Number((backend.activeFlightSimulation || {}).totalJumps || 0) < stepStartFlightJumps
                   && stepStartFlightJumps > 0
        if (k === "flight_fill_fuel") {
            const sim = backend.activeFlightSimulation || {}
            const stops = sim.stops || []
            const curActs = stops.length > 0 ? ((stops[0].actions || []).length) : 0
            return curActs > stepStartStopActions || (String(sim.status || "") !== "BLOCKED" && curActs >= stepStartStopActions)
        }
        if (k === "inspect_flight_map")
            return tripView !== null && tripView.flightPlanner !== null && tripView.flightPlanner.mapTourInteracted === true
        if (k === "select_wave2")
            return backend.selectedPlanIndex === 1
        if (k === "open_shopping")
            return planView !== null && (planView.subTab === 2 || planView.subTab === 3)
        if (k === "run_auto_assess")
            return (backend.goalsList || []).length !== stepStartGoalCount
                   || String(backend.lastActionNotice || "").indexOf("Assessed") >= 0
        if (k === "toggle_normal_env")
            return finderView !== null && finderView.normalEnvChecked === true
        if (k === "open_market_browser")
            return marketView !== null && marketView.subTab === 1
        return false
    }

    Timer {
        id: autoAdvanceTimer
        interval: 240
        repeat: false
        onTriggered: {
            if (root.tourActive && root.currentStep.autoAdvance && root.currentTaskDone)
                root.nextStep()
        }
    }

    onCurrentTaskDoneChanged: {
        if (currentTaskDone && hasTask && tourActive) {
            stepCompletedFlag = true
            if (currentStep.autoAdvance) {
                autoAdvanceTimer.restart()
            } else {
                // Expand spotlight to frame the updated keepClear section cleanly
                layoutSettleTimer.restart()
            }
        }
    }

    function findItemByObjectName(parentItem, name) {
        if (!parentItem || !name) return null
        if (parentItem.objectName === name && parentItem.visible && parentItem.width > 0 && parentItem.height > 0)
            return parentItem
        const kids = parentItem.children || []
        for (let i = 0; i < kids.length; ++i) {
            const c = kids[i]
            if (!c || c === root) continue
            const found = findItemByObjectName(c, name)
            if (found) return found
        }
        return null
    }

    function itemRect(name, pad) {
        if (!name || !targetRoot) return null
        const t = findItemByObjectName(targetRoot, name)
        if (!t) return null
        const pt = t.mapToItem(root, 0, 0)
        const p = pad || 0
        const rx = Math.max(0, pt.x - p)
        const ry = Math.max(0, pt.y - p)
        const rw = Math.min(root.width - rx, t.width + p * 2)
        const rh = Math.min(root.height - ry, t.height + p * 2)
        if (rw <= 4 || rh <= 4) return null
        return { x: rx, y: ry, w: rw, h: rh }
    }

    function refreshSpotlight() {
        if (!tourActive) {
            hasTarget = false
            hasKeepClear = false
            return
        }

        // After completing an interactive task, frame the updated keepClear section in green!
        const activeSpotName = (hasTask && currentTaskDone && currentStep.keepClear)
                               ? currentStep.keepClear
                               : (currentStep.target || "")
        const sRect = itemRect(activeSpotName, 2)
        if (sRect) {
            spotX = sRect.x; spotY = sRect.y; spotW = sRect.w; spotH = sRect.h
            hasTarget = true
        } else {
            hasTarget = false
        }

        const cRect = itemRect(currentStep.keepClear || "", 4)
        if (cRect) {
            clearX = cRect.x; clearY = cRect.y; clearW = cRect.w; clearH = cRect.h
            hasKeepClear = true
        } else if (hasTarget) {
            clearX = spotX; clearY = spotY; clearW = spotW; clearH = spotH
            hasKeepClear = true
        } else {
            hasKeepClear = false
        }

        updateCardPosition()
    }

    function overlapArea(ax, ay, aw, ah, bx, by, bw, bh, gap) {
        const g = gap || 0
        const ox = Math.max(0, Math.min(ax + aw, bx + bw + g) - Math.max(ax, bx - g))
        const oy = Math.max(0, Math.min(ay + ah, by + bh + g) - Math.max(ay, by - g))
        return ox * oy
    }

    function updateCardPosition() {
        const cw = tourCard.width
        const ch = Math.max(130, tourCard.implicitHeight)
        const margin = 12
        const topSafe = backend.demoMode ? 58 : 34
        const botSafe = root.height - 26

        // Preserve user's custom dragged position (only clamp inside window bounds)
        if (userDragged) {
            tourCard.x = Math.round(Math.max(4, Math.min(root.width - cw - 4, tourCard.x)))
            tourCard.y = Math.round(Math.max(4, Math.min(root.height - ch - 4, tourCard.y)))
            cardPlacement = "free"
            return
        }

        if (!hasTarget || currentStep.preferPos === "center") {
            cardPlacement = "center"
            tourCard.x = Math.round((root.width - cw) / 2)
            tourCard.y = Math.round((root.height - ch) / 2)
            return
        }

        // Union of spotlight target + keepClear section that must NOT be hidden
        let ax = spotX, ay = spotY, aw = spotW, ah = spotH
        if (hasKeepClear) {
            const minX = Math.min(ax, clearX)
            const minY = Math.min(ay, clearY)
            const maxX = Math.max(ax + aw, clearX + clearW)
            const maxY = Math.max(ay + ah, clearY + clearH)
            ax = minX; ay = minY; aw = maxX - minX; ah = maxY - minY
        }

        const gap = 12
        const clampX = function(v) { return Math.max(margin, Math.min(root.width - cw - margin, v)) }
        const clampY = function(v) { return Math.max(topSafe, Math.min(botSafe - ch, v)) }

        const pref = currentStep.preferPos || "right"
        const candidates = [
            { name: "right",        x: ax + aw + gap,                    y: clampY(spotY + (spotH - ch) / 2) },
            { name: "left",         x: ax - cw - gap,                    y: clampY(spotY + (spotH - ch) / 2) },
            { name: "below",        x: clampX(spotX + (spotW - cw) / 2), y: Math.max(topSafe, ay + ah + gap) },
            { name: "above",        x: clampX(spotX + (spotW - cw) / 2), y: ay - ch - gap },
            { name: "bottom-right", x: root.width - cw - margin,         y: botSafe - ch },
            { name: "bottom-left",  x: margin,                           y: botSafe - ch },
            { name: "top-right",    x: root.width - cw - margin,         y: topSafe },
            { name: "top-left",     x: margin,                           y: topSafe }
        ]

        // Move preferred placement to the front
        candidates.sort(function(a, b) {
            if (a.name === pref) return -1
            if (b.name === pref) return 1
            return 0
        })

        // Pass 1: Find first candidate fully inside window with ZERO overlap against avoid-union
        for (let i = 0; i < candidates.length; ++i) {
            const c = candidates[i]
            if (c.x < margin - 1 || c.x + cw > root.width - margin + 1) continue
            if (c.y < topSafe - 1 || c.y + ch > botSafe + 1) continue
            if (overlapArea(c.x, c.y, cw, ch, ax, ay, aw, ah, 8) === 0) {
                cardPlacement = (c.name === "right" || c.name === "left" || c.name === "above" || c.name === "below")
                                ? c.name : "free"
                tourCard.x = Math.round(c.x)
                tourCard.y = Math.round(c.y)
                return
            }
        }

        // Pass 2: Strictly avoid the spotlighted element itself, minimizing overlap with keepClear
        let best = null
        let bestScore = 1e18
        for (let i = 0; i < candidates.length; ++i) {
            const c = candidates[i]
            const cx = clampX(c.x)
            const cy = clampY(c.y)
            const spotHit = overlapArea(cx, cy, cw, ch, spotX, spotY, spotW, spotH, 6)
            const avoidHit = overlapArea(cx, cy, cw, ch, ax, ay, aw, ah, 4)
            const score = spotHit * 100000 + avoidHit + (c.name === pref ? 0 : 10)
            if (score < bestScore) {
                bestScore = score
                best = { name: c.name, x: cx, y: cy }
            }
        }

        cardPlacement = "free"
        tourCard.x = Math.round(best ? best.x : (root.width - cw) / 2)
        tourCard.y = Math.round(best ? best.y : (botSafe - ch))
    }

    Timer {
        id: layoutSettleTimer
        interval: 80
        repeat: false
        onTriggered: root.refreshSpotlight()
    }

    onWidthChanged: if (tourActive) layoutSettleTimer.restart()
    onHeightChanged: if (tourActive) layoutSettleTimer.restart()

    function openWelcome() {
        welcomePopup.open()
    }

    function startTour(withDemo, startAtStep) {
        welcomePopup.close()
        if (!tourActive)
            preTourView = currentViewIndex
        if (withDemo && !backend.demoMode)
            backend.startDemoMode()
        stepIndex = startAtStep || 0
        tourActive = true
        applyCurrentStep()
    }

    function openConnectStep() {
        welcomePopup.close()
        stepIndex = 0
        tourActive = true
        applyCurrentStep()
    }

    function applyCurrentStep() {
        if (!tourActive || stepIndex < 0 || stepIndex >= steps.length)
            return
        autoAdvanceTimer.stop()
        stepCompletedFlag = false
        userDragged = false
        stepStartGoalCount = (backend.goalsList || []).length
        stepStartShopCount = (backend.shoppingItems || []).length

        const st = steps[stepIndex]
        if (st.needsDemo && !backend.demoMode && !backend.hasApiKey)
            backend.startDemoMode()

        // Reset view sub-states when entering specific scenario tasks so the user performs them live
        if (st.taskKey === "open_repairs" && opsView)
            opsView.prodRepTab = 0
        if (st.taskKey === "select_wave2")
            backend.selectedPlanIndex = 0
        if (st.taskKey === "open_shopping" && planView)
            planView.subTab = 0
        if (st.taskKey === "toggle_normal_env" && finderView)
            finderView.resetNormalEnv()
        if (st.taskKey === "open_market_browser" && marketView)
            marketView.subTab = 0
        if (tripView) {
            if (st.demoFlightIndex !== undefined) {
                backend.setSelectedFlightIndex(st.demoFlightIndex)
                if (tripView.flightPlanner)
                    tripView.flightPlanner.selectedStopIndex = 0
            }
            if (st.tripSubTab !== undefined) {
                tripView.subTabIndex = st.tripSubTab
                if (st.tripSubTab === 1)
                    Qt.callLater(function() { tripView.fitFlightMap() })
            } else if (st.view === 5 || st.taskKey === "open_trip_tab" || st.taskKey === "trip_add_repairs") {
                tripView.subTabIndex = 0
            }
            if (st.taskKey === "inspect_flight_map" && tripView.flightPlanner)
                tripView.flightPlanner.resetMapTourFlag()
        }

        const fSim = backend.activeFlightSimulation || {}
        stepStartFlightJumps = Number(fSim.totalJumps || 0)
        const fStops = fSim.stops || []
        stepStartStopActions = fStops.length > 0 ? ((fStops[0].actions || []).length) : 0

        root.requestView(st.view)
        layoutSettleTimer.restart()
    }

    function nextStep() {
        if (stepIndex < steps.length - 1) {
            stepIndex += 1
            applyCurrentStep()
        }
    }

    function prevStep() {
        if (stepIndex > 0) {
            stepIndex -= 1
            applyCurrentStep()
        }
    }

    function closeTour(exitDemo) {
        autoAdvanceTimer.stop()
        const shouldRestore = Boolean(exitDemo) || backend.hasSavedLiveState
        const restoreView = preTourView
        tourActive = false
        hasTarget = false
        hasKeepClear = false
        userDragged = false
        backend.markOnboardingSeen()
        if (shouldRestore && backend.demoMode) {
            backend.exitDemoMode()
            root.requestView(restoreView)
        }
    }

    // =========================================================================
    // 1. STRICT INTERACTION LOCK + SPOTLIGHT DIM SURROUND
    // =========================================================================
    Item {
        visible: root.tourActive
        anchors.fill: parent
        z: 40

        // Centered backdrop when step has no target (Setup / Complete) — blocks ALL input
        Rectangle {
            visible: !root.hasTarget
            anchors.fill: parent
            color: "#7a080b0f"
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.AllButtons
                onWheel: function(w) { w.accepted = true }
            }
        }

        // 4 surrounding panes around the spotlight hole.
        // During Phase 1 Overview, keep workspace crystal clear so every screen is 100% readable!
        // Each pane blocks clicks, hovers, and scroll wheels outside the spotlight hole.
        readonly property color surroundColor: root.isOverview ? "#10080b0f" : "#5e080b0f"

        Rectangle {
            visible: root.hasTarget
            x: 0; y: 0; width: parent.width; height: Math.max(0, root.spotY)
            color: parent.surroundColor
            MouseArea {
                anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.AllButtons
                onWheel: function(w) { w.accepted = true }
            }
        }
        Rectangle {
            visible: root.hasTarget
            x: 0; y: root.spotY + root.spotH
            width: parent.width; height: Math.max(0, parent.height - (root.spotY + root.spotH))
            color: parent.surroundColor
            MouseArea {
                anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.AllButtons
                onWheel: function(w) { w.accepted = true }
            }
        }
        Rectangle {
            visible: root.hasTarget
            x: 0; y: root.spotY; width: Math.max(0, root.spotX); height: root.spotH
            color: parent.surroundColor
            MouseArea {
                anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.AllButtons
                onWheel: function(w) { w.accepted = true }
            }
        }
        Rectangle {
            visible: root.hasTarget
            x: root.spotX + root.spotW; y: root.spotY
            width: Math.max(0, parent.width - (root.spotX + root.spotW)); height: root.spotH
            color: parent.surroundColor
            MouseArea {
                anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.AllButtons
                onWheel: function(w) { w.accepted = true }
            }
        }

        // Hole input blocker: active whenever the step is NON-INTERACTIVE (Phase 1 Overview)
        // OR after the user has completed the current interactive task (prevents stray clicks!)
        MouseArea {
            visible: root.hasTarget && !root.holeInteractive
            x: root.spotX; y: root.spotY; width: root.spotW; height: root.spotH
            hoverEnabled: true
            acceptedButtons: Qt.AllButtons
            onWheel: function(w) { w.accepted = true }
        }

        // Pulsing APEX Amber/Green Highlight Ring around the active UI element
        Rectangle {
            id: spotRing
            visible: root.hasTarget
            x: root.spotX
            y: root.spotY
            width: root.spotW
            height: root.spotH
            color: "transparent"
            border.width: 2
            border.color: (root.currentTaskDone && root.hasTask) ? theme.green : theme.accent

            Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            Behavior on y { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            Behavior on width { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            Behavior on height { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

            SequentialAnimation on opacity {
                running: root.tourActive && root.hasTarget && !(root.currentTaskDone && root.hasTask)
                loops: Animation.Infinite
                NumberAnimation { from: 1.0; to: 0.45; duration: 700; easing.type: Easing.InOutSine }
                NumberAnimation { from: 0.45; to: 1.0; duration: 700; easing.type: Easing.InOutSine }
            }
        }
    }

    // =========================================================================
    // 2. DRAGGABLE, COLLISION-FREE APEX TUTORIAL DIALOGUE BOX
    // =========================================================================
    Rectangle {
        id: tourCard
        objectName: "tourCard"
        visible: root.tourActive
        width: root.isOverview ? 396 : 416
        implicitHeight: cardCol.implicitHeight + 2
        z: 50
        color: "#f71a1d22"
        border.width: 2
        border.color: (root.currentTaskDone && root.hasTask) ? theme.green : theme.accent

        Behavior on x { enabled: !headerDrag.drag.active; NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
        Behavior on y { enabled: !headerDrag.drag.active; NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }

        onImplicitHeightChanged: if (root.tourActive) root.updateCardPosition()

        // Swallow stray clicks/scrolls inside card padding so nothing passes underneath
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.AllButtons
            onWheel: function(w) { w.accepted = true }
            z: -1
        }

        // Directional accent bar facing the spotlighted element (hidden if user dragged box freely)
        Rectangle {
            visible: root.hasTarget && !root.userDragged && root.cardPlacement === "right"
            anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter
            x: -6; width: 6; height: 28
            color: (root.currentTaskDone && root.hasTask) ? theme.green : theme.accent
        }
        Rectangle {
            visible: root.hasTarget && !root.userDragged && root.cardPlacement === "left"
            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
            anchors.rightMargin: -6; width: 6; height: 28
            color: (root.currentTaskDone && root.hasTask) ? theme.green : theme.accent
        }
        Rectangle {
            visible: root.hasTarget && !root.userDragged && root.cardPlacement === "below"
            anchors.top: parent.top; anchors.horizontalCenter: parent.horizontalCenter
            y: -6; width: 32; height: 6
            color: (root.currentTaskDone && root.hasTask) ? theme.green : theme.accent
        }
        Rectangle {
            visible: root.hasTarget && !root.userDragged && root.cardPlacement === "above"
            anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottomMargin: -6; width: 32; height: 6
            color: (root.currentTaskDone && root.hasTask) ? theme.green : theme.accent
        }

        ColumnLayout {
            id: cardCol
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            spacing: 0

            // Draggable APEX Slate-Blue Header
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 26
                color: theme.header

                MouseArea {
                    id: headerDrag
                    anchors.fill: parent
                    cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                    drag.target: tourCard
                    drag.axis: Drag.XAndYAxis
                    drag.minimumX: 4
                    drag.maximumX: Math.max(4, root.width - tourCard.width - 4)
                    drag.minimumY: 4
                    drag.maximumY: Math.max(4, root.height - tourCard.height - 4)
                    onPressed: {
                        root.userDragged = true
                        root.cardPlacement = "free"
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 6
                    spacing: 6

                    Label {
                        text: "⋮⋮"
                        font.pixelSize: 10; font.bold: true; color: "#7f96a6"
                    }
                    Label {
                        text: root.currentStep.badge
                        font.pixelSize: 9; font.bold: true
                        color: root.isOverview ? theme.cyan : theme.accent
                    }
                    Label {
                        Layout.fillWidth: true
                        text: root.currentStep.title
                        font.pixelSize: 11; font.bold: true; color: "#eceff2"; elide: Text.ElideRight
                    }
                    Label {
                        text: qsTr("DRAG")
                        font.pixelSize: 8; color: "#7f96a6"
                    }
                    ApexButton {
                        compact: true; text: "×"
                        onClicked: root.closeTour(false)
                    }
                }
            }

            // Progress bar
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 3
                color: "#15171b"
                Rectangle {
                    anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
                    width: parent.width * ((root.stepIndex + 1) / root.steps.length)
                    color: (root.currentTaskDone && root.hasTask) ? theme.green
                         : (root.isOverview ? theme.cyan : theme.accent)
                }
            }

            // Body
            ColumnLayout {
                Layout.fillWidth: true
                Layout.margins: 12
                spacing: 8

                Label {
                    Layout.fillWidth: true
                    text: root.currentStep.body
                    font.pixelSize: 11
                    color: theme.foreground
                    wrapMode: Text.Wrap
                    lineHeight: 1.25
                }

                // Interactive Action Task Box (Phase 2 Scenario Gate)
                Rectangle {
                    visible: root.hasTask
                    Layout.fillWidth: true
                    implicitHeight: taskRow.implicitHeight + 12
                    color: root.currentTaskDone ? "#1c3322" : "#3a2c12"
                    border.width: 1
                    border.color: root.currentTaskDone ? theme.green : theme.accent

                    RowLayout {
                        id: taskRow
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 6
                        Label {
                            text: root.currentTaskDone ? qsTr("✓ DONE:") : qsTr("▶ ACTION:")
                            font.pixelSize: 10; font.bold: true
                            color: root.currentTaskDone ? theme.green : theme.accent
                        }
                        Label {
                            Layout.fillWidth: true
                            text: root.currentTaskDone
                                  ? (root.currentStep.doneText || qsTr("Done! Click NEXT → to continue."))
                                  : root.currentStep.taskText
                            font.pixelSize: 10; font.bold: root.currentTaskDone
                            color: root.currentTaskDone ? "#c8f2d1" : "#f3e2bc"
                            wrapMode: Text.Wrap
                        }
                    }
                }

                // Step 0 inline Read-Only FIO Connect Form
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: root.stepIndex === 0
                    spacing: 6

                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        ApexInput {
                            id: tourFioUser
                            Layout.fillWidth: true
                            placeholderText: qsTr("FIO Username")
                        }
                        ApexSelect {
                            id: tourExchange
                            Layout.preferredWidth: 72
                            model: ["AI1", "CI1", "NC1", "IC1", "CI2", "NC2"]
                        }
                    }

                    ApexInput {
                        id: tourFioKey
                        Layout.fillWidth: true
                        placeholderText: qsTr("FIO Read-Only API Key")
                        echoMode: TextInput.Password
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        ApexButton {
                            enabled: tourFioUser.text.trim().length > 0 && tourFioKey.text.trim().length > 0
                            text: qsTr("CONNECT & SYNC LIVE")
                            onClicked: {
                                backend.connectFioFromWalkthrough(tourFioUser.text, tourFioKey.text, tourExchange.currentText)
                                root.tourActive = false
                                root.hasTarget = false
                            }
                        }
                        ApexButton {
                            Layout.fillWidth: true
                            primary: true
                            text: qsTr("START GUIDED TOUR →")
                            onClicked: {
                                if (!backend.demoMode)
                                    backend.startDemoMode()
                                root.stepIndex = 1
                                root.applyCurrentStep()
                            }
                        }
                    }
                }

                // Final Step Action Row
                RowLayout {
                    Layout.fillWidth: true
                    visible: root.stepIndex === root.steps.length - 1
                    spacing: 6
                    ApexButton {
                        visible: backend.hasSavedLiveState
                        Layout.fillWidth: true
                        primary: true
                        text: qsTr("RESTORE MY LIVE GAME STATE")
                        onClicked: root.closeTour(true)
                    }
                    ApexButton {
                        visible: !backend.hasSavedLiveState
                        Layout.fillWidth: true
                        primary: true
                        text: qsTr("CONNECT MY FIO ACCOUNT")
                        onClicked: {
                            root.stepIndex = 0
                            root.applyCurrentStep()
                        }
                    }
                    ApexButton {
                        visible: !backend.hasSavedLiveState
                        Layout.fillWidth: true
                        text: qsTr("EXIT DEMO & START CLEAN")
                        onClicked: root.closeTour(true)
                    }
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                // Navigation Footer
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    ApexButton {
                        compact: true
                        enabled: root.stepIndex > 0
                        text: qsTr("← BACK")
                        onClicked: root.prevStep()
                    }
                    Item { Layout.fillWidth: true }
                    ApexButton {
                        compact: true
                        visible: root.isOverview && !root.isLastOverview
                        text: qsTr("Skip to Scenario")
                        onClicked: {
                            root.stepIndex = root.firstScenarioStepIndex()
                            root.applyCurrentStep()
                        }
                    }
                    ApexButton {
                        compact: true
                        visible: root.stepIndex > 0 && root.stepIndex < root.steps.length - 1 && root.hasTask && !root.currentTaskDone
                        text: qsTr("Skip step")
                        onClicked: root.nextStep()
                    }
                    ApexButton {
                        compact: true
                        visible: root.stepIndex > 0 && root.stepIndex < root.steps.length - 1
                        enabled: !root.hasTask || root.currentTaskDone
                        primary: !root.hasTask || root.currentTaskDone
                        text: root.isLastOverview ? qsTr("START SCENARIO →") : qsTr("NEXT →")
                        onClicked: root.nextStep()
                    }
                    ApexButton {
                        compact: true
                        visible: root.stepIndex === root.steps.length - 1
                        text: backend.hasSavedLiveState ? qsTr("DONE & RESTORE") : qsTr("DONE")
                        onClicked: root.closeTour(backend.hasSavedLiveState)
                    }
                }
            }
        }
    }

    // =========================================================================
    // 3. FIRST-RUN OPTIONAL WELCOME MODAL
    // =========================================================================
    Popup {
        id: welcomePopup
        objectName: "welcomePopup"
        anchors.centerIn: Overlay.overlay
        width: 490
        height: 248
        modal: true
        focus: true
        Overlay.modal: Rectangle { color: "#bb0d0f12" }
        closePolicy: Popup.CloseOnEscape
        padding: 0
        background: Rectangle {
            color: theme.surface
            border.color: theme.accent
            border.width: 1
            radius: 0
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0
            LayoutMirroring.enabled: root.rightToLeft
            LayoutMirroring.childrenInherit: true

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 28
                color: theme.header
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 8
                    Image { source: "qrc:/prunops.svg"; Layout.preferredWidth: 16; Layout.preferredHeight: 16; sourceSize: Qt.size(16, 16) }
                    Label {
                        text: root.hasLiveUser ? qsTr("INTERACTIVE TOUR") : qsTr("WELCOME TO PRUN OPS")
                        font.pixelSize: 11; font.bold: true; color: "#e8eef2"
                    }
                    Label { text: root.hasLiveUser ? "DEMO" : "SETUP"; font.pixelSize: 9; color: "#7f96a6" }
                    Item { Layout.fillWidth: true }
                    ApexButton {
                        compact: true; text: "×"
                        onClicked: {
                            welcomePopup.close()
                            if (!root.hasLiveUser)
                                backend.markOnboardingSeen()
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: 16
                spacing: 10

                Label {
                    Layout.fillWidth: true
                    text: root.hasLiveUser
                          ? qsTr("Safe Sandbox Tour (Your Live Game State Is Protected)")
                          : qsTr("Clean-slate Prosperous Universe Operations Center")
                    font.pixelSize: 13; font.bold: true; color: theme.accent
                }

                Label {
                    Layout.fillWidth: true
                    text: root.hasLiveUser
                          ? qsTr("Starting the tour will save and pause your live company state (%1), then load isolated in-memory test data (Demo Logistics Corp) so you can walk through every feature safely.").arg(backend.settingsMap.companyCode || backend.fioUsername || "LIVE")
                          : qsTr("Your workspace starts completely blank — no pre-loaded bases, goals, or personal data. All FIO syncing is 100% read-only and stored locally on your machine.")
                    font.pixelSize: 11; color: theme.foreground; wrapMode: Text.Wrap
                }

                Label {
                    Layout.fillWidth: true
                    text: root.hasLiveUser
                          ? qsTr("As soon as you finish or close the tour, your exact live company state, plans, goals, and trips are restored automatically with zero trace of test data.")
                          : qsTr("Take the optional two-part tutorial? First a quick overview of every screen (including the Flight Planner & Galaxy Map), then a hands-on scenario in Demo Mode (nothing is saved to disk).")
                    font.pixelSize: 11; color: theme.muted; wrapMode: Text.Wrap
                }

                Item { Layout.fillHeight: true }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    ApexButton {
                        Layout.fillWidth: true
                        primary: true
                        text: qsTr("START INTERACTIVE TUTORIAL")
                        onClicked: root.startTour(true, 1)
                    }
                    ApexButton {
                        visible: !root.hasLiveUser
                        Layout.fillWidth: true
                        text: qsTr("CONNECT FIO NOW")
                        onClicked: root.openConnectStep()
                    }
                    ApexButton {
                        visible: root.hasLiveUser
                        Layout.preferredWidth: 110
                        text: qsTr("Cancel")
                        onClicked: welcomePopup.close()
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: !root.hasLiveUser
                    Item { Layout.fillWidth: true }
                    ApexButton {
                        compact: true
                        text: qsTr("Skip — Start with Blank Workspace")
                        onClicked: {
                            welcomePopup.close()
                            backend.markOnboardingSeen()
                        }
                    }
                }
            }
        }
    }
}
