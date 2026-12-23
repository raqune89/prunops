import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Standalone floating APEX Help & Operations Manual window.
// Non-modal so users can keep it open beside PrUn Ops while reading instructions.
Window {
    id: helpWin
    objectName: "help"
    width: 1060
    height: 720
    minimumWidth: 740
    minimumHeight: 500
    visible: false
    flags: Qt.Window | Qt.FramelessWindowHint
    title: qsTr("PRUN OPS // HELP & FEATURE GUIDE")
    color: theme.background

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    property bool rightToLeft: false
    property int selectedCategory: 0
    property string lightboxSource: ""
    property string lightboxCaption: ""
    property bool lightboxActualSize: false
    readonly property bool opened: visible
    signal requestLaunchTour()
    signal requestOpenFeedback()

    function openLightbox(src, cap) {
        lightboxSource = src || ""
        lightboxCaption = cap || ""
        lightboxActualSize = false
    }

    function closeLightbox() {
        lightboxSource = ""
        lightboxCaption = ""
        lightboxActualSize = false
    }

    function open() {
        show()
        raise()
        requestActivate()
    }

    function closeWindow() {
        hide()
    }

    function toggle() {
        if (visible) hide()
        else open()
    }

    Shortcut {
        sequence: "Escape"
        enabled: helpWin.visible && helpWin.active
        onActivated: {
            if (helpWin.lightboxSource.length > 0) {
                helpWin.closeLightbox()
            } else if (searchBox.activeFocus) {
                searchBox.focus = false
            } else {
                helpWin.hide()
            }
        }
    }

    readonly property var categories: [
        {
            code: "00. START",
            title: qsTr("Getting Started & FIO Setup"),
            summary: qsTr("First-time setup, 100% read-only FIO API keys, automatic base import, and how the Demo Mode Tour protects your live data."),
            sections: [
                {
                    cmd: "FIO",
                    title: qsTr("1. Connecting Your Read-Only FIO API Key"),
                    body: qsTr("PrUn Ops reads your live bases, inventories, ships, production queues, and CX order books through the community FIO API (rest.fnar.net). It never asks for your Prosperous Universe password and never sends in-game commands.\n\n• Step 1: Install the FIO browser extension (or Refined PrUn with FIO enabled) and log into APEX so FIO syncs your company.\n• Step 2: Open the FIO web portal → Account → API Keys → create a new key with 'Allow Writes' UNCHECKED (Read-Only).\n• Step 3: In PrUn Ops, click SET (or press ',') and enter your FIO Username, Read-Only API Key, Exchange (AI1/CI1/NC1/IC1/CI2/NC2), Ship Hold Cap (default 500t / 500m³), and Round-Trip Fuel (SF / FF).\n• Step 4: Click SAVE, then SYNC (or press 'R')."),
                    tip: qsTr("First-Sync Auto-Import: On a blank workspace, your very first live FIO sync automatically detects your CX exchange and imports all of your live bases, buildings, and active recipes into 02. PLAN!")
                },
                {
                    cmd: "TOUR",
                    title: qsTr("2. Safe Demo Mode & Interactive Tour"),
                    body: qsTr("Open Help → Interactive Guided Tour (or click LAUNCH TOUR in the top-right of this Help window) anytime to run the two-phase guided walkthrough:\n\n• Phase 1 (Overview): Non-interactive showcase explaining what each of the 6 tabs is for.\n• Phase 2 (Scenario): Hands-on 10-step APEX spotlight mission with Demo Logistics Corp (DEMO).\n\nIf you have already synced your real company, starting the tour automatically saves your live game state first, loads isolated in-memory test data (zero disk writes), and restores your exact live state as soon as you finish or close the tour."),
                    tip: qsTr("Every tutorial box can be dragged anywhere by grabbing its ⋮⋮ header bar.")
                },
                {
                    cmd: "DATA",
                    title: qsTr("3. Local Storage, Updates & Privacy"),
                    body: qsTr("All plans, goals, haul/shopping lists, growth metrics, and cached FIO data stay 100% on your own computer:\n\n• Linux / macOS: ~/.local/share/prunops/\n• Windows: %LOCALAPPDATA%\\prunops\\\n\nPrUn Ops makes zero telemetry calls. It contacts rest.fnar.net when you sync FIO, and optionally checks GitHub Releases (api.github.com/repos/raqune89/prunops/releases/latest) for new app versions (toggleable in Settings or triggered manually via Help → Check for Updates...). On Windows, auto-updates verify SHA256SUMS.txt before launching the in-place installer."),
                    tip: qsTr("All calculations run offline using your last synced FIO cache — you can plan expansions and trips even without internet access.")
                }
            ]
        },
        {
            code: "01. OPS",
            title: qsTr("01. OPS — Live Operations, Burn & Repairs"),
            summary: qsTr("Your daily command center: monitor cash, workforce & queued production burn, fleet fuel, automated repair alerts, and safe-to-sell exports."),
            sections: [
                {
                    cmd: "KPI",
                    title: qsTr("Top Telemetry Strip"),
                    image: "qrc:/help/01_ops.png",
                    imageCaption: qsTr("01. OPS — Live Burn, Fleet Fuel, Repairs, Haul Packing & Storage Inventories"),
                    body: qsTr("• Spendable Cash: Your liquid currency balance at your faction's CX (AIC, CIS, NCC, or ICA).\n• Daily Net Profit: Combined daily net profit of all Base Plans marked 'Include in Empire Rollup' (●) on 02. PLAN.\n• Liquidation Value: Spendable Cash + Live Inventories (valued at Bid) + Active Empire Base CapEx. Note: Buying prefabs or consumables temporarily reduces Liquidation slightly because of Ask-to-Bid spread and freight fuel.\n• Next Plan Funded: Shows how close your liquid cash is to funding the construction Shopping List of the plan currently selected in 02. PLAN."),
                    tip: ""
                },
                {
                    cmd: "XIT BURN",
                    title: qsTr("Live Burn, Queued Inputs & Safe-to-Sell"),
                    body: qsTr("Combines your live workforce burn (WF) with your real in-game production queue inputs (PROD) parsed directly from FIO /production:\n\n• Queued: Running orders deduct inputs immediately in APEX, while queued orders leave inputs sitting in Base Store until they begin. This column shows how much stock is already spoken for by queued orders — flagging SHORT Q! in red if stock falls below your queue.\n• Days & Status: Flags RESTOCK! (red), WATCH (amber), HOLDING (cyan), OK or SURPLUS (green).\n• Safe Sell: Exact quantity you can safely export and sell right now without starving workers or stalling queues. Local products hold back 7d local WF + max(Queued, 1d) local production inputs; net-imported consumables stay at 0.\n• 14d Buy & '+' button: Flags net imports below a 14-day buffer. Click '+' to send that exact restock quantity straight to 06. TRIP (the 06. TRIP tab will pulse amber to notify you!)."),
                    tip: qsTr("Click any column header (Stock, Queued, Days, Status, Safe Sell, Buy Cost) to sort ascending or descending.")
                },
                {
                    cmd: "FLT",
                    title: qsTr("Fleet Fuel, Jumps & Ship Naming"),
                    body: qsTr("Tracks every ship's live SF (STL) and FF (FTL) tanks, remaining jump capacity, current location / flight ETA, and your home base fuel reserve.\n\n• Ships running low on FF or SF are highlighted with REFUEL warnings.\n• Ship names set inside APEX (FLT → ship → Configuration) sync automatically here, or click EDIT on any ship row to assign a local nickname inside PrUn Ops.\n• Click any ship row to open its floating SHP Inspector Buffer showing live cargo hold contents, condition, repair mats, and inline nickname editing."),
                    tip: ""
                },
                {
                    cmd: "PROD / REP",
                    title: qsTr("Production Lines & Automated Repair Tracker"),
                    body: qsTr("Use the tabbed tile on the right to switch between:\n\n• PRODUCTION LINES: Live active vs. queued order counts and real efficiency per building group. Idle lines highlight in red.\n• REPAIRS: Tracks live Condition %, age in days, and estimated 'Due In' days until 80% condition for every building group and every ship.\n\nWhy 80%? In Prosperous Universe, buildings degrade over 180 days and repair materials round UP to whole units per building — repairing at 95% wastes credits, whereas waiting until ~75–80% is optimal. When anything drops to ≤80%, the REPAIRS tab turns red and '+ DUE → 06. TRIP' queues the net missing repair materials (after subtracting Base Store stock) directly into 06. TRIP."),
                    tip: qsTr("Only materials you don't already hold in your Base Store are added when clicking '+ DUE → 06. TRIP'.")
                },
                {
                    cmd: "HAUL / INV",
                    title: qsTr("Quick Haul Packing & Live Storage"),
                    body: qsTr("• PACK SURPLUS: One-click loads every Safe Sell > 0 item from your Base Store into your Outbound Haul (automatically skipping fuel, building prefabs, and imported consumables).\n• + BUY RESTOCK: Sends all red/amber 14d burn restocks to 06. TRIP.\n• 06. TRIP →: Opens the full round-trip sales + shopping planner.\n• LIVE STORAGE INVENTORIES: Shows square APEX material chips for your Base Store, Warehouses, and Ships."),
                    tip: ""
                }
            ]
        },
        {
            code: "02. PLAN",
            title: qsTr("02. PLAN — Base Simulator & Expansion Planner"),
            summary: qsTr("Your built-in PRUNplanner replacement: simulate bases, auto-sync real running recipes, clone safe what-if drafts, and compare marginal ROI."),
            sections: [
                {
                    cmd: "PLAN",
                    title: qsTr("Managing Plans & Draft Expansions"),
                    image: "qrc:/help/02_plan.png",
                    imageCaption: qsTr("02. PLAN — Base Plans, Planet Modifiers, Buildings & Live Auto-Sync Recipe Mix"),
                    body: qsTr("Every planet starts with 500 Area (Core Module uses 25 Area, leaving 475 buildable Area).\n\n• ● (Include in Empire Rollup): Check this ONLY on plans representing your real active bases. Checked plans feed 01. OPS Daily Net Profit and 03. EMPIRE.\n• CLONE: Duplicate your live base into a draft (unchecked ●) to test adding new buildings safely without distorting your live empire numbers.\n• RENAME: Rename any plan inline under Planet & Modifiers (click the planet fertility link below it to open its floating PLI buffer).\n• SYNC BASES: Imports or refreshes your real FIO bases and live building counts."),
                    tip: qsTr("Always keep one live ● plan per real planet, plus separate unchecked Draft plans for Wave 2 / Wave 3 expansions!")
                },
                {
                    cmd: "SIM",
                    title: qsTr("Buildings, Active Recipe Mix & Live Auto-Sync (Recipes + Experts)"),
                    body: qsTr("• Add Building: Type any ticker or name (e.g. FRM, FP, HB1, RIG, PP1) into the autocomplete box and press Enter or click + ADD.\n• Active Recipe Mix & Live Experts (Auto-sync): When Auto-sync is checked, PrUn Ops inspects your real running and queued FIO /production orders and automatically fills BOTH your exact recipes/runtime weights (W:) AND your active Expert counts (0–5) inferred directly from live production Efficiency & Condition!\n• Manual What-Ifs: Clicking '+' / '-' on any recipe weight or adding/removing a recipe automatically pauses Auto-sync so your manual tests are never overwritten on sync. Click SYNC LIVE anytime to re-snap to your real in-game queues.\n• Click any square building or material icon in the table or recipe strips to open its floating APEX BLD or MAT buffer."),
                    tip: qsTr("Recipe tiles match APEX's square material icons with batch amounts so you can verify inputs and outputs at a glance.")
                },
                {
                    cmd: "IO / SHOP / CMP",
                    title: qsTr("Material I/O, Shopping List & Compare Plans"),
                    body: qsTr("• Material I/O: Daily net production, consumption, exports, imports, weight (t/d), volume (m³/d), and daily value.\n• Shopping List: Exact prefabs & raw construction materials needed to build the selected plan. Toggle 'Diff vs Live Base' to show only the NEW buildings in an expansion draft, and 'Subtract Inventory' to exclude prefabs you already own. Click '+ SEND ALL TO 06. TRIP' or '+ SHOP' per row to add them straight to your next CX trip.\n• Compare Plans: Ranks every saved plan side-by-side with Δ Net Profit/d, Δ CapEx, and Marginal ROI Payback Days so you always build the fastest-paying upgrade first."),
                    tip: ""
                }
            ]
        },
        {
            code: "03. EMPIRE",
            title: qsTr("03. EMPIRE — Multi-Base Rollup, Goals & Growth Log"),
            summary: qsTr("Combine all active bases into one empire balance, auto-generate prioritized goals from live company state, and log net-worth growth."),
            sections: [
                {
                    cmd: "EMP IO",
                    title: qsTr("Combined Empire Material Balance"),
                    body: qsTr("Aggregates every plan marked ● (Include in Empire Rollup) into a single net export/import table across all your planets.\n\n• EXPORT rows (green): Your net empire-wide daily surplus to sell at the CX.\n• IMPORT rows (amber): Net consumables or inputs your empire must buy — click '+14d' on any import row to drop a 14-day restock directly into 06. TRIP."),
                    tip: ""
                },
                {
                    cmd: "GOALS",
                    title: qsTr("Auto-Assessed Roadmap, Live Tracking & Full Goal Buffer"),
                    image: "qrc:/help/03_empire.png",
                    imageCaption: qsTr("03. EMPIRE — Combined Material Balance, Auto-Updating Roadmap & Growth Log"),
                    body: qsTr("• Active & Fulfilled In-Game Contracts (CONTR): Any active contracts (CLOSED / PARTIALLY_FULFILLED / OPEN) from FIO (/contract/allcontracts) automatically appear at the top of Active with a distinct cyan left accent stripe, CONTR badge, live due countdown, and condition progress bar. Once fulfilled in-game, contracts automatically move to the Completed tab. Click any contract row (or CONTD ↗) to open its floating CONTD buffer.\n• AUTO-ASSESS (≤10): Scans your live FIO state — burn buffers, base/ship fuel reserves, idle or low queues, ≤80% repairs, active experts, housing, unused plot area, and expansion payback — and fills up to 10 prioritized goals. Completed green goals (Ready ✓) are NEVER removed by AUTO-ASSESS; they stay until you explicitly click ✓ ACK or ×.\n• Universal Automatic Updates: Every advisor-generated goal tracks live progress automatically on every FIO sync — numeric telemetry goals (AIC, AIC/d, Area, Bases, Fuel, Burn buffers, Housing, Queues) update live fractional progress bars and counts, and every condition goal (including Experts, Repairs, Luxuries, Settler Tier, and Corp/PRO) automatically flips to green 100% · Ready ✓ as soon as it is resolved in-game.\n• Click Any Goal Row: Opens a floating GOAL Inspector Buffer showing the full untruncated title, complete rationale notes, live telemetry breakdown, and quick ✓ ACK / EDIT / DELETE buttons.\n• ✓ ACK & Completed Tab: Click '✓ ACK' on any finished goal to archive it into the Completed tab for future review."),
                    tip: qsTr("Click SUGGEST to preview individual advisor recommendations before adding them one by one.")
                },
                {
                    cmd: "LOG",
                    title: qsTr("Daily Metrics & Growth Log"),
                    body: qsTr("Click '+ LOG SNAPSHOT' (with an optional note like 'Built Wave 1 (+1 HB1, +2 FRM)') to record a timestamped snapshot of your Cash, Liquidation Value, Net Worth Δ, Cashflow/d, Area, Pioneers, Satisfaction, and COGC.\n\nEach click appends a new timestamped entry so you can track progression across builds and waves."),
                    tip: ""
                }
            ]
        },
        {
            code: "04. FINDER",
            title: qsTr("04. FINDER — 4,576-Planet Galaxy Scout"),
            summary: qsTr("Scout the entire Prosperous Universe galaxy offline with exact BFS jump distances, resource deposits, COGC filters, and one-click plan creation."),
            sections: [
                {
                    cmd: "PLI",
                    title: qsTr("Syncing & Filtering the Galaxy Index"),
                    image: "qrc:/help/04_finder.png",
                    imageCaption: qsTr("04. FINDER — Offline 4,576-Planet Galaxy Scout & Deposit Inspector"),
                    body: qsTr("• SYNC 4,576 PLANETS: Downloads all star systems and planets once (~2 MB cached locally). After that, every search runs instantaneously offline.\n• Search Filters:\n  - Planet name or ID (e.g. 'Harmonia' or 'ZV-896b')\n  - Resource ticker + Min % concentration (e.g. H2O ≥ 25% or FEO ≥ 30%)\n  - Jumps ≤: Exact shortest-path BFS FTL jump distance from your active CX exchange\n  - Active COGC: Filter by active planet Chamber of Global Commerce bonus\n  - Fertile: Only planets supporting agriculture (FRM / ORC)\n  - Normal Env: Hides harsh gravity/temperature/pressure planets that require expensive extra environmental construction mats (TSH/INS/MGC/SEA)."),
                    tip: qsTr("For Base #1 and Base #2, always check 'Normal Env' to avoid massive early environmental CapEx!")
                },
                {
                    cmd: "RES",
                    title: qsTr("Inspecting Planets & Creating Base Plans"),
                    body: qsTr("• Click any column header (ID, Planet, Jmp, Fert %, Env, Active COGC) to sort results.\n• Click any planet row to inspect its exact Gravity, Temperature, Pressure, Environmental Mats required, and clickable deposit chips in the bottom inspector.\n• Double-click any planet row (or click OPEN BUFFER) to open its standalone floating PLI Inspector Buffer.\n• Click '+ CREATE PLAN' to immediately create a new Base Plan on that planet and jump straight into 02. PLAN!"),
                    tip: ""
                }
            ]
        },
        {
            code: "05. MARKET",
            title: qsTr("05. MARKET — Recipe Leaderboard & CX Browser"),
            summary: qsTr("Rank all 404 PrUn recipes by true Net Profit per Area and inspect live CX order books with one-click shopping."),
            sections: [
                {
                    cmd: "REC",
                    title: qsTr("Recipe Net-Profit Leaderboard"),
                    image: "qrc:/help/05_market.png",
                    imageCaption: qsTr("05. MARKET — 404-Recipe Net/Area Leaderboard & Clickable Square Chips"),
                    body: qsTr("Calculates real daily profitability for every PrUn recipe using live CX prices from your selected exchange:\n\n• Net/Area = (Revenue/d − Inputs/d − Workforce Burn/d − 180d Repair/d) ÷ Building Area.\n• Ranking by Net/Area shows which industries generate the most profit per plot square (since every planet is capped at 500 Area).\n• Filters: Search by output/recipe, filter by Building (type-to-search autocomplete) or Workforce Tier (PIO/SET/TEC/ENG/SCI), adjust Efficiency %, and keep 'Liquid Only' checked to hide illiquid/stale items with fake high spreads.\n• Click any building or material chip in the table to open its floating BLD or MAT Inspector Buffer."),
                    tip: qsTr("Click any column header (Area, Rev/d, Inputs/d, WF+Rep/d, Net/d, Net/Area, Demand) to sort the leaderboard.")
                },
                {
                    cmd: "CXM",
                    title: qsTr("CX Market Browser"),
                    body: qsTr("Switch to the 'CX Market Browser' sub-tab to browse live Ask, Bid, Average, Spread %, Supply, and Demand for every commodity on your active CX.\n\n• Click '+ SHOP' on any row to open the shopping quantity picker (-100/-10/-1, custom amount, or +1/+10/+100) and send units straight to 06. TRIP (the 06. TRIP tab will pulse amber to confirm)."),
                    tip: ""
                }
            ]
        },
        {
            code: "06. TRIP",
            title: qsTr("06. TRIP — Quick Trip, Flight Planner & Galaxy Map"),
            summary: qsTr("Use CX Quick Trip for fast 2-leg base-to-CX runs, or switch to Flight Planner & Map for multi-stop routes, per-leg weight/volume/fuel simulation, contract legs, and a zoomable galaxy map."),
            sections: [
                {
                    cmd: "VERDICT",
                    title: qsTr("CX Quick Trip: Verdict & Buying Power"),
                    image: "qrc:/help/06_trip.png",
                    imageCaption: qsTr("06. TRIP — Round-Trip Haul Out, Return Shopping, Buying Power & Trip Verdict"),
                    body: qsTr("• Buying Power at CX = Current Liquid Cash + Outbound Sales Revenue. Selling your exports at the CX funds your return shopping list in the same trip!\n• After Shop: Remaining cash balance once you buy everything on your Return Shopping list (turns red if you exceed Buying Power).\n• TRIP VERDICT:\n  - WORTH IT (green): Round-trip fuel cost is ≤10% of total cargo value moved (exports + return purchases) and fits within cash & ship hold.\n  - LOW MARGIN (amber): Fuel eats 10–25% of cargo value — consider waiting for more surplus or combining a shopping run.\n  - OVER BUDGET / OVER HOLD (red): Click 'FIT BUDGET & HOLD' to trim automatically.\n• Click '→ OPEN IN FLIGHT PLANNER' anytime to convert your Quick Trip into an editable multi-leg flight itinerary."),
                    tip: qsTr("Always check both Outbound Hold % and Return Hold % — starter ships hold 500t AND 500m³ (whichever hits 100% first caps the load).")
                },
                {
                    cmd: "HAUL OUT",
                    title: qsTr("Outbound Sales Leg (Base → CX)"),
                    body: qsTr("• PACK SURPLUS: Loads all Safe Sell > 0 items from your Base Store automatically.\n• Custom & Stepper Controls: Both the Manual Add bar and every cargo row let you enter any custom amount directly or step by -100, -10, -1, +1, +10, or +100."),
                    tip: ""
                },
                {
                    cmd: "SHOP IN",
                    title: qsTr("Return Shopping Leg (CX → Base) & FIT BUDGET & HOLD"),
                    body: qsTr("Add items from anywhere in the app ('+' in XIT BURN, '+ SHOP' in 02. PLAN / 05. MARKET / CONTD, '+14d' in EMP IO, or MAT Inspector) — every button lets you type a custom amount or step by -100, -10, -1, +1, +10, or +100! On 06. TRIP you can also edit any row inline with the same stepper or use the one-click toolbar:\n\n• + BURN RESTOCK: Adds all consumables/inputs below 14 days.\n• + PLAN BUILD: Adds net missing construction prefabs for your active plan.\n• + BASE FUEL: Tops up your home base SF & FF fuel reserves.\n• + REPAIRS: Adds net missing repair mats for every building/ship at ≤80% condition.\n• FIT BUDGET & HOLD: Automatically trims lower-priority items in strict priority order (FUEL → BURN → BUILD/MANUAL) until your shopping list fits BOTH your Buying Power at CX and your ship's 500t / 500m³ hold!"),
                    tip: qsTr("Priority order ensures you never accidentally trim return fuel or critical workforce consumables when buying construction prefabs.")
                },
                {
                    cmd: "FLT PLAN",
                    title: qsTr("Multi-Leg Flight Planner (Pickups, Drop-offs & Fuel)"),
                    body: qsTr("Switch to the 'FLIGHT PLANNER & MAP' sub-tab to plan complex multi-stop journeys across bases, CX stations, warehouses, and planets:\n\n• Live Ship Specs & Presets: Choose any real FIO ship (auto-loading exact cargo hold caps, SF/FF tank capacities, ship volume, flow rate, and optional live cargo/fuel) or Starter / WCB / VCB / LCB / Custom presets.\n• Per-Stop Actions (MANIFEST): Schedule LOAD, UNLOAD, BUY, SELL, REFUEL_SF, and REFUEL_FF at every stop with instant base-store stock reality checks.\n• Per-Leg Simulation: Uses exact FIO star-system 3D parsec routing to calculate hops, parsecs, FTL (FF) and STL (SF) fuel burn, remaining tank levels, and carried Weight/Volume % — flagging OVERWEIGHT, OVER-VOLUME, SHORT SF/FF, LOW FUEL, or NEGATIVE CARGO automatically. Click any leg's fuel pill to override with exact APEX SFC values.\n• ⚡ OPTIMIZE ROUTE: Pick a Start stop, optional End stop (or Open-ended / Return to Start), choose MIN FUEL or MIN JUMPS, and keep pickups before drop-offs automatically. Uses exact Held-Karp optimization (≤12 free stops) with live savings preview — and you can still rearrange any stop manually with ↑ / ↓ afterwards.\n• One-Click Helpers: '+ CONTRACT' imports active FIO shipping/delivery contracts; '+ FILL NEEDED FUEL' adds exact SF/FF needed for remaining legs; '→ DROP' pairs on-board cargo straight into the next stop; save & clone reusable routes in flights.json."),
                    tip: qsTr("Use the SPLIT / MAP / MANIFEST toggle to focus full-screen on either the Galaxy Map or the stop cargo manifests.")
                },
                {
                    cmd: "GALAXY",
                    title: qsTr("Interactive Zoomable Galaxy Map"),
                    body: qsTr("Visualizes all synced star systems, jump lanes, CX hubs, bases, live ships, and multi-leg flight paths:\n\n• Pan & Zoom: Drag to pan and scroll to zoom smoothly from full Galaxy view down to Region labels and System orbital rings showing individual planets and CX stations.\n• Clean Focus & Direction: FOCUS LEG mode (default) spotlights your selected leg with outlined Bezier chevrons while dimming the rest of the route — toggle ALL LEGS anytime in the RUN bar. Jump-through transit systems show hollow rings (○) so you can easily tell them apart from numbered landing stops.\n• Click to Act: Double-click any system to zoom in; single-click to open its System Drawer and add any planet or CX station directly as a flight stop ('+ STOP'). Click any numbered Stop pin or RUN leg chip to inspect that stop's manifest."),
                    tip: qsTr("If planets inside a system aren't listed yet, click 'SYNC 4,576 PLANETS' in 04. FINDER once to populate the full offline index.")
                }
            ]
        },
        {
            code: "BUFFERS",
            title: qsTr("Floating APEX Inspector Buffers"),
            summary: qsTr("Just like Prosperous Universe APEX buffers: click almost any goal, material, building, ship, or planet to open a floating details window with drill-down history."),
            sections: [
                {
                    cmd: "INSPECT",
                    title: qsTr("Clickable Assets Across the Entire App"),
                    image: "qrc:/help/07_inspector.png",
                    imageCaption: qsTr("Floating MAT Buffer — Live CX Order Book, Base Burn, Holdings & Clickable Recipes"),
                    body: qsTr("Click any of the following anywhere in PrUn Ops to open its floating APEX Inspector window:\n\n• CONTD (Active cyan CONTR rows at the top of 03. EMPIRE Goals, plus fulfilled contracts in Completed): Matches real in-game PrUn conditions (Explore planet, Pick up, Deliver, Provide/Deliver Shipment, Receive Payment, Fulfill Faction Contract) with dependency tags (Requires #0). Click any planet pill to jump straight to 04. FINDER with that planet selected, or click any material pill to jump straight to 05. MARKET!\n• GOAL (03. EMPIRE Active & Completed rows): Shows the full untruncated title, full notes/rationale, live progress bar, ETA, live telemetry context, and ✓ ACK / EDIT / DELETE controls.\n• MAT (Any square commodity chip on any screen): Shows weight/volume, live CX Order Book (Ask/Bid/Avg/Spread/Supply/Demand), live Base Burn & Safe-Sell, Holdings across every storage, Produced By & Used In recipes, quick '+ BUY IN 06. TRIP' / '+ SELL IN HAUL OUT' buttons, and '05. MARKET ↗'.\n• BLD (Any square building chip or building repair row): Shows Area, Industry, Workforce, Base CapEx, 180d Repair/d, live condition & repair mats, Construction Materials, and all Recipes.\n• SHP (Any ship row in 01. OPS FLEET or REPAIRS): Shows location/ETA, SF/FF fuel, condition/age/due days, inline local nickname SAVE, live Cargo Hold chips, and Repair Materials.\n• PLI (02. PLAN planet link or 04. FINDER double-click / OPEN BUFFER): Shows jumps, Normal/Harsh Env, COGC, fertility/G/T/P, Resource Deposits, Environmental Mats, 'OPEN IN 04. FINDER ↗', and '+ CREATE BASE PLAN'."),
                    tip: qsTr("Recursive Supply-Chain Drill-Down: Click any building or material chip INSIDE the Inspector window to jump straight to it, then use '← BACK' to retrace your steps (press Esc to close).")
                }
            ]
        },
        {
            code: "KEYS & FAQ",
            title: qsTr("Keyboard Shortcuts, UI Alerts & FAQ"),
            summary: qsTr("All keyboard shortcuts, unfocused tab notifications, CX pricing modes, and answers to common questions."),
            sections: [
                {
                    cmd: "KEYS",
                    title: qsTr("Keyboard Shortcuts & Menu Bar"),
                    body: qsTr("Use the top APEX Menu Bar (File, View, Tools, Help) or press shortcuts directly:\n\n• 1 – 6 : Switch directly between 01. OPS, 02. PLAN, 03. EMPIRE, 04. FINDER, 05. MARKET, and 06. TRIP\n• R : Sync live FIO data now\n• Ctrl++ / Ctrl+- / Ctrl+0 : Zoom interface in, out, or reset to 100% (saved automatically)\n• F11 : Toggle full screen\n• / : Focus the search box on 04. FINDER, 05. MARKET, or 06. TRIP\n• N : Create a new Base Plan\n• A : Open the Goal Advisor suggestions popup\n• , : Open resizable Settings window (FIO credentials, ship hold, fuel, zoom, data folder)\n• ? : Toggle this floating Help & Feature Guide window\n• Esc : Unfocus an active text/search box (or close the active dialog/window/screenshot zoom)\n• Q / Ctrl+Q : Quit PrUn Ops"),
                    tip: qsTr("Hover over any column header, KPI card, or toolbar button for an instant APEX tooltip explaining how the metric is calculated.")
                },
                {
                    cmd: "UI",
                    title: qsTr("Tab Pulse Notifications & Column Sorting"),
                    body: qsTr("• 06. TRIP Amber Tab Pulse: Whenever an item is added to, removed from, or updated in your Outbound Haul or Return Shopping list while you are on another tab (for example, clicking '+' in XIT BURN or PACK SURPLUS on 01. OPS), the 06. TRIP tab subtly pulses amber until you switch to it.\n• Clickable Column Sorting: Click any column header in Burn, Repairs, Plan I/O, Shopping List, Goals, Planet Finder, Recipe Leaderboard, or CX Market Browser to sort ascending (▲) or descending (▼)."),
                    tip: ""
                },
                {
                    cmd: "CX / SELL",
                    title: qsTr("Pricing Modes (Bid, Ask, Avg, Mid)"),
                    body: qsTr("Use the CX and SELL dropdowns in the top bar anytime:\n\n• Bid (Recommended default for Sell): Instant liquidation price into existing CX buy orders — gives conservative, realistic profit numbers.\n• Ask: Price of existing CX sell orders (optimistic sell price if you post your own sell orders and wait).\n• Avg: Recent FIO traded average.\n• Mid: Midpoint between Bid and Ask.\n\nPurchases (inputs, restocks, prefabs, repairs) default to Ask so costs are never underestimated."),
                    tip: ""
                },
                {
                    cmd: "FAQ",
                    title: qsTr("Common Questions"),
                    body: qsTr("• Why did my ship still show cargo after unloading in APEX?\n  FIO updates from the browser extension when you view your ship/base inventory in APEX (usually within 15–60 seconds). Open the storage window in APEX, wait a few seconds, then press R in PrUn Ops.\n\n• Why does my RIG chip show 5 H2O when APEX shows 6 units?\n  APEX rounds extraction batches up to whole units and stretches the cycle timer proportionally (e.g. 5.14 units / 4.8h becomes 6 units / 5h 36m). Daily extraction output and profit math are 100% identical!\n\n• Why did Liquidation drop slightly after building or buying prefabs?\n  Buying at Ask and valuing inventory at Bid reflects the real CX spread plus freight fuel spent — once your new buildings produce, Daily Net Profit climbs right back up."),
                    tip: ""
                },
                {
                    cmd: "FEEDBACK",
                    title: qsTr("Reporting Bugs & Suggesting Features"),
                    body: qsTr("Open Help → Report Bug / Suggest Feature... (or click the FEEDBACK button in the header of this Help window) to open a structured GitHub Issue form:\n\n• Pre-filled with your exact PrUn Ops version, OS, and sanitized system info (zero FIO API keys or company data are ever included).\n• Click COPY DIAGNOSTICS to copy the safe 3-line summary to your clipboard.\n• Browse & upvote existing bugs or suggestions with 👍 before opening a duplicate."),
                    tip: qsTr("Separate Dev builds carry a cyan DEV logo and store data in an isolated directory so you can safely test pre-releases alongside Production.")
                }
            ]
        }
    ]

    readonly property var displayedSections: {
        const q = searchBox.text.trim().toLowerCase()
        if (q.length === 0) {
            const cat = categories[Math.max(0, Math.min(selectedCategory, categories.length - 1))]
            const out = []
            for (let i = 0; i < cat.sections.length; ++i) {
                const s = cat.sections[i]
                out.push({
                    catCode: cat.code,
                    catTitle: cat.title,
                    cmd: s.cmd,
                    title: s.title,
                    body: s.body,
                    tip: s.tip,
                    image: s.image || "",
                    imageCaption: s.imageCaption || ""
                })
            }
            return out
        }
        const matches = []
        for (let c = 0; c < categories.length; ++c) {
            const cat = categories[c]
            for (let i = 0; i < cat.sections.length; ++i) {
                const s = cat.sections[i]
                const hay = (cat.code + " " + cat.title + " " + s.cmd + " " + s.title + " " + s.body + " " + (s.tip || "")).toLowerCase()
                if (hay.indexOf(q) >= 0) {
                    matches.push({
                        catCode: cat.code,
                        catTitle: cat.title,
                        cmd: s.cmd,
                        title: s.title,
                        body: s.body,
                        tip: s.tip,
                        image: s.image || "",
                        imageCaption: s.imageCaption || ""
                    })
                }
            }
        }
        return matches
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        LayoutMirroring.enabled: helpWin.rightToLeft
        LayoutMirroring.childrenInherit: true

        // Top APEX Header Strip (drag to move frameless window)
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 32
            color: theme.topBar

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.SizeAllCursor
                onPressed: helpWin.startSystemMove()
            }

            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 8

                Image {
                    source: (typeof isDevBuild !== "undefined" && isDevBuild) ? "qrc:/prunops-dev.svg" : "qrc:/prunops.svg"
                    Layout.preferredWidth: 16; Layout.preferredHeight: 16
                    sourceSize: Qt.size(16, 16)
                }
                Label {
                    text: qsTr("PRUN OPS HELP & MANUAL")
                    font.pixelSize: 11; font.bold: true; color: "#e8eef2"
                }
                Label {
                    text: "HELP"
                    font.pixelSize: 9; color: theme.cyan
                }

                Item { Layout.fillWidth: true }

                ApexInput {
                    id: searchBox
                    Layout.preferredWidth: 230
                    placeholderText: qsTr("Search all help topics...")
                }

                ApexButton {
                    compact: true
                    visible: searchBox.text.length > 0
                    text: "×"
                    onClicked: searchBox.text = ""
                }

                ApexButton {
                    text: qsTr("FEEDBACK")
                    toolTip: qsTr("Report a bug or suggest a feature via GitHub Issues.")
                    onClicked: {
                        helpWin.hide()
                        helpWin.requestOpenFeedback()
                    }
                }

                ApexButton {
                    primary: true
                    text: qsTr("LAUNCH TOUR")
                    onClicked: {
                        helpWin.hide()
                        helpWin.requestLaunchTour()
                    }
                }

                ApexButton {
                    text: qsTr("CLOSE")
                    onClicked: helpWin.hide()
                }
            }
        }

        // Main Split: Left Categories | Right Detailed Manual
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 4
            Layout.margins: 4

            // LEFT CATEGORY SIDEBAR
            Rectangle {
                Layout.fillWidth: false
                Layout.preferredWidth: 214
                Layout.minimumWidth: 214
                Layout.maximumWidth: 214
                Layout.fillHeight: true
                color: theme.surface
                border.width: 1
                border.color: theme.border

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 24
                        color: theme.header
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            Label { text: qsTr("FEATURE CATEGORIES"); font.pixelSize: 10; font.bold: true; color: "#e2e8ed" }
                            Item { Layout.fillWidth: true }
                            Label { text: String(helpWin.categories.length); font.pixelSize: 9; color: theme.cyan }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: helpWin.categories
                        delegate: Rectangle {
                            id: catRow
                            required property int index
                            required property var modelData
                            readonly property bool active: searchBox.text.trim().length === 0 && helpWin.selectedCategory === index
                            width: ListView.view.width
                            height: 44
                            color: active ? "#332a17" : (catMouse.containsMouse ? "#2c2f34" : (index % 2 === 1 ? theme.rowAlt : "transparent"))

                            Rectangle {
                                visible: catRow.active
                                anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
                                width: 3; color: theme.accent
                            }
                            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 8
                                anchors.topMargin: 5
                                anchors.bottomMargin: 5
                                spacing: 1

                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        text: modelData.code
                                        font.pixelSize: 10; font.bold: true
                                        color: catRow.active ? theme.accent : theme.cyan
                                    }
                                    Item { Layout.fillWidth: true }
                                    Label {
                                        text: qsTr("%1 topics").arg(modelData.sections.length)
                                        font.pixelSize: 9; color: theme.muted
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.title
                                    font.pixelSize: 10; font.bold: catRow.active
                                    color: catRow.active ? "#ececec" : theme.foreground
                                    elide: Text.ElideRight
                                }
                            }

                            MouseArea {
                                id: catMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    searchBox.text = ""
                                    helpWin.selectedCategory = index
                                    contentScroll.contentY = 0
                                }
                            }
                        }
                    }
                }
            }

            // RIGHT DETAILED INSTRUCTIONS PANE
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: theme.surface
                border.width: 1
                border.color: theme.border

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    // Category Banner Header
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: bannerCol.implicitHeight + 14
                        color: theme.header

                        ColumnLayout {
                            id: bannerCol
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 2

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Label {
                                    text: searchBox.text.trim().length > 0
                                          ? qsTr("SEARCH RESULTS")
                                          : helpWin.categories[helpWin.selectedCategory].code
                                    font.pixelSize: 10; font.bold: true; color: theme.accent
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: searchBox.text.trim().length > 0
                                          ? qsTr("Matching topics for \"%1\"").arg(searchBox.text.trim())
                                          : helpWin.categories[helpWin.selectedCategory].title
                                    font.pixelSize: 12; font.bold: true; color: "#eceff2"
                                    elide: Text.ElideRight
                                }
                                Label {
                                    text: qsTr("%1 section(s)").arg(helpWin.displayedSections.length)
                                    font.pixelSize: 10; color: theme.cyan
                                }
                            }

                            Label {
                                visible: searchBox.text.trim().length === 0
                                Layout.fillWidth: true
                                text: helpWin.categories[helpWin.selectedCategory].summary
                                font.pixelSize: 10; color: "#a5b8c6"
                                wrapMode: Text.Wrap
                            }
                        }
                    }

                    // Scrollable Topic Cards
                    Flickable {
                        id: contentScroll
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        contentWidth: width
                        contentHeight: sectionsCol.implicitHeight + 20
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        ColumnLayout {
                            id: sectionsCol
                            width: contentScroll.width - 20
                            x: 10
                            y: 10
                            spacing: 10

                            Repeater {
                                model: helpWin.displayedSections
                                delegate: Rectangle {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    implicitHeight: secCol.implicitHeight + 2
                                    color: "#1b1d20"
                                    border.width: 1
                                    border.color: theme.border

                                    ColumnLayout {
                                        id: secCol
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        spacing: 0

                                        // Topic Header Bar
                                        Rectangle {
                                            Layout.fillWidth: true
                                            implicitHeight: 24
                                            color: "#222b33"
                                            RowLayout {
                                                anchors.fill: parent
                                                anchors.leftMargin: 8
                                                anchors.rightMargin: 8
                                                spacing: 8
                                                Rectangle {
                                                    implicitWidth: cmdLbl.implicitWidth + 8
                                                    implicitHeight: 16
                                                    color: "#332a17"
                                                    border.width: 1
                                                    border.color: theme.accent
                                                    Label {
                                                        id: cmdLbl
                                                        anchors.centerIn: parent
                                                        text: modelData.cmd
                                                        font.pixelSize: 9; font.bold: true; color: theme.accent
                                                    }
                                                }
                                                Label {
                                                    Layout.fillWidth: true
                                                    text: modelData.title
                                                    font.pixelSize: 11; font.bold: true; color: "#e8eef2"
                                                    elide: Text.ElideRight
                                                }
                                                Label {
                                                    visible: searchBox.text.trim().length > 0
                                                    text: modelData.catCode
                                                    font.pixelSize: 9; font.bold: true; color: theme.cyan
                                                }
                                            }
                                        }

                                        // Detailed Instructions Body
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            Layout.margins: 10
                                            spacing: 8

                                            Label {
                                                Layout.fillWidth: true
                                                text: modelData.body
                                                font.pixelSize: 11
                                                color: theme.foreground
                                                wrapMode: Text.Wrap
                                                lineHeight: 1.32
                                            }

                                            // High-Resolution Click-to-Enlarge Screen Preview
                                            Rectangle {
                                                id: snipBox
                                                visible: (modelData.image || "").length > 0
                                                Layout.fillWidth: true
                                                implicitHeight: snipCol.implicitHeight + 12
                                                color: "#121417"
                                                border.width: 1
                                                border.color: snipMouse.containsMouse ? theme.accent : theme.border

                                                ColumnLayout {
                                                    id: snipCol
                                                    anchors.left: parent.left
                                                    anchors.right: parent.right
                                                    anchors.top: parent.top
                                                    anchors.margins: 6
                                                    spacing: 5

                                                    Image {
                                                        Layout.fillWidth: true
                                                        Layout.preferredHeight: sourceSize.width > 0
                                                                                ? Math.min(460, width * (sourceSize.height / sourceSize.width))
                                                                                : 300
                                                        source: modelData.image || ""
                                                        fillMode: Image.PreserveAspectFit
                                                        smooth: true
                                                        mipmap: true
                                                    }

                                                    RowLayout {
                                                        Layout.fillWidth: true
                                                        spacing: 8
                                                        Label {
                                                            Layout.fillWidth: true
                                                            text: modelData.imageCaption || ""
                                                            font.pixelSize: 10
                                                            color: theme.cyan
                                                            wrapMode: Text.Wrap
                                                        }
                                                        Label {
                                                            text: qsTr("CLICK TO ENLARGE ↗")
                                                            font.pixelSize: 9; font.bold: true
                                                            color: snipMouse.containsMouse ? theme.accent : theme.muted
                                                        }
                                                    }
                                                }

                                                MouseArea {
                                                    id: snipMouse
                                                    anchors.fill: parent
                                                    hoverEnabled: true
                                                    cursorShape: Qt.PointingHandCursor
                                                    onClicked: helpWin.openLightbox(modelData.image, modelData.imageCaption)
                                                }
                                            }

                                            // Optional Amber Pro Tip Callout
                                            Rectangle {
                                                visible: (modelData.tip || "").length > 0
                                                Layout.fillWidth: true
                                                implicitHeight: tipRow.implicitHeight + 10
                                                color: "#2e2412"
                                                border.width: 1
                                                border.color: "#7a5819"

                                                RowLayout {
                                                    id: tipRow
                                                    anchors.fill: parent
                                                    anchors.margins: 6
                                                    spacing: 6
                                                    Label {
                                                        text: qsTr("TIP:")
                                                        font.pixelSize: 10; font.bold: true; color: theme.accent
                                                        Layout.alignment: Qt.AlignTop
                                                    }
                                                    Label {
                                                        Layout.fillWidth: true
                                                        text: modelData.tip || ""
                                                        font.pixelSize: 10; color: "#f0dfb9"
                                                        wrapMode: Text.Wrap
                                                        lineHeight: 1.25
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            Label {
                                visible: helpWin.displayedSections.length === 0
                                Layout.fillWidth: true
                                Layout.topMargin: 24
                                text: qsTr("No help topics matched your search. Clear the search box to browse all categories.")
                                font.pixelSize: 11; color: theme.muted
                                horizontalAlignment: Text.AlignHCenter
                            }
                        }
                    }
                }
            }
        }
    }

    // Full-Window Screenshot Zoom Lightbox Overlay
    Rectangle {
        visible: helpWin.lightboxSource.length > 0
        anchors.fill: parent
        z: 500
        color: "#e80d1014"

        MouseArea {
            anchors.fill: parent
            onClicked: helpWin.closeLightbox()
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 8

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 30
                color: theme.header
                border.width: 1; border.color: theme.border

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10; anchors.rightMargin: 8
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: helpWin.lightboxCaption || qsTr("Screenshot Preview")
                        font.pixelSize: 11; font.bold: true; color: "#f0f3f6"
                        elide: Text.ElideRight
                    }
                    ApexButton {
                        compact: true
                        primary: helpWin.lightboxActualSize
                        text: helpWin.lightboxActualSize ? qsTr("FIT TO WINDOW") : qsTr("100% ACTUAL SIZE")
                        onClicked: helpWin.lightboxActualSize = !helpWin.lightboxActualSize
                    }
                    ApexButton {
                        compact: true
                        text: qsTr("CLOSE (ESC)")
                        onClicked: helpWin.closeLightbox()
                    }
                }
            }

            Flickable {
                id: lightFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: helpWin.lightboxActualSize ? Math.max(width, lightImg.sourceSize.width) : width
                contentHeight: helpWin.lightboxActualSize ? Math.max(height, lightImg.sourceSize.height) : height
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }

                Image {
                    id: lightImg
                    anchors.centerIn: helpWin.lightboxActualSize ? undefined : parent
                    width: helpWin.lightboxActualSize ? sourceSize.width : lightFlick.width
                    height: helpWin.lightboxActualSize ? sourceSize.height : lightFlick.height
                    source: helpWin.lightboxSource
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    mipmap: true
                }
            }
        }
    }

    FramelessEdges {
        targetWindow: helpWin
        borderColor: theme.border
    }
}
