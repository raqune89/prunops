# PrUn Ops (`prunops`)

A fast, standalone, cross-platform **Prosperous Universe** base planner, round-trip shopping calculator, and live operations center styled after the native **APEX** interface.

Built with **C++17** and **Qt6 Quick** (CMake) with zero OS-specific runtime dependencies—runs natively on **Windows**, **Linux**, and **macOS**. All company data is fetched **read-only** from the community **FIO** API and stored locally on your machine.

![PrUn Ops — 01. OPS Live Operations Dashboard](docs/screenshots/01_ops.png)

---

## Why Use PrUn Ops? (No PRUNplanner Experience Needed)

In Prosperous Universe, making money comes down to four questions:
1. **What is my base running low on—and what can I safely sell without stalling my queues?** → **`01. OPS`**
2. **If I build or upgrade buildings, will they actually make money—and how many days until they pay for themselves?** → **`02. PLAN`**
3. **Which planet should I settle next, and which recipes make the most profit per plot area?** → **`04. FINDER`** & **`05. MARKET`**
4. **Is a flight to the Commodity Exchange (CX) worth the fuel cost—and how much can I afford & fit on the return trip?** → **`06. TRIP`**

**PrUn Ops** answers all four in one offline-capable desktop app, using your real live company data from FIO and live CX prices.

---

## Installation

### Windows

#### Option A: Windows Installer (Recommended — Automatic In-Place Updates)
1. Go to the **[Releases](https://github.com/raqune89/prunops/releases)** page and download **`prunops-windows-x64-setup.exe`**.
2. Run the custom APEX-styled installer — it installs per-user by default (no admin prompt required), creates a **Start Menu** shortcut (plus optional Desktop icon), and registers cleanly in Windows **Installed Apps**.
3. **Automatic Updates:** On launch (or via **`Help → Check for Updates...`**), PrUn Ops checks GitHub Releases and prompts you with the changelog when a newer version is available. Clicking **`UPDATE NOW`** downloads the new installer, **verifies its SHA-256 checksum against `SHA256SUMS.txt`**, upgrades in-place, and relaunches automatically — all your FIO credentials, plans, goals, trips, and cached data in `%LOCALAPPDATA%\prunops\` are **always preserved**. *(You can disable launch update checks anytime in Settings.)*

#### Option B: Portable `.zip` (No Install Required)
1. Download **`prunops-windows-x64.zip`** from **[Releases](https://github.com/raqune89/prunops/releases)** and click **Extract All...** to any folder (e.g. `C:\Apps\prunops\`).
2. Open the extracted `prunops` folder (containing **`prunops.exe`**, docs, and a tidy `runtime/` subfolder) and double-click **`prunops.exe`** (keep `runtime/` next to `prunops.exe`).

- *SmartScreen Note:* Because this is an unsigned open-source hobby build, Windows SmartScreen may show a warning on first launch—click **More info → Run anyway**. Both the installer and portable `.zip` are built and smoke-tested on a clean Windows environment directly by GitHub Actions with published `SHA256SUMS.txt` checksums and GitHub Build Provenance attestations (never uploaded manually), or you can build from source below.

#### Windows (Build from Source via MSYS2)
1. Install **[MSYS2](https://www.msys2.org/)** and open the **MSYS2 UCRT64** terminal.
2. Install dependencies and build:
   ```bash
   pacman -S --needed git mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-declarative mingw-w64-ucrt-x86_64-qt6-svg
   git clone https://github.com/raqune89/prunops.git
   cd prunops
   cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ctest --test-dir build --output-on-failure
   ./build/prunops.exe
   ```

### Linux & macOS

- **Prebuilt Linux Binary (with 1-Click Auto-Update):** Arch / Omarchy users can download **`prunops-linux-x86_64`** from **[Releases](https://github.com/raqune89/prunops/releases)** (`chmod +x` and place in `~/.local/bin/prunops`). Clicking **`UPDATE NOW`** inside PrUn Ops downloads the latest Linux binary + `SHA256SUMS.txt`, verifies the SHA-256 checksum, atomically replaces the executable, and relaunches into the new version automatically!

#### Prerequisites
- C++17 compiler (`g++` or `clang++`), `cmake` (`≥ 3.21`), and **Qt 6** (`qt6-base`, `qt6-declarative`, `qt6-svg`):
  - **Arch Linux / Omarchy:** `sudo pacman -S --needed base-devel cmake qt6-base qt6-declarative qt6-svg`
  - **Ubuntu / Debian:** `sudo apt install build-essential cmake qt6-base-dev qt6-declarative-dev libqt6svg6-dev qml6-module-qtquick-controls qml6-module-qtquick-layouts`
  - **Fedora:** `sudo dnf install gcc-c++ cmake qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtsvg-devel`
  - **macOS (Homebrew):** `brew install cmake qt@6 && export CMAKE_PREFIX_PATH="$(brew --prefix qt@6)"`

#### Build, Test & Install
```bash
git clone https://github.com/raqune89/prunops.git
cd prunops

./bin/build
./bin/test -V
cmake --install build --prefix ~/.local
```

Run `prunops` from your terminal or launch **PrUn Ops** from your app launcher.

---

## First-Time Setup: Optional Walkthrough & Connecting FIO (5 Minutes)

**PrUn Ops** starts completely blank on a fresh install—zero pre-loaded company data, goals, or plans—and uses the community **[FIO](https://fio.fnar.net/)** API (**100% read-only**). It never asks for your Prosperous Universe password, never executes in-game actions, makes zero telemetry calls, and only talks to `rest.fnar.net` (plus an optional GitHub Releases update check you can toggle in **Settings**).

- **Optional Two-Phase Interactive Tutorial (`Help → Interactive Guided Tour`):** On first launch (or anytime via **`Help → Interactive Guided Tour`** or **`LAUNCH TOUR`** inside the **`HELP`** window), you can take a guided walkthrough powered by an in-memory **Demo Mode** company (*Demo Logistics Corp* — nothing is written to disk):
  1. **Phase 1 — Quick Screen Overview:** Non-interactive tour of all 6 tabs explaining what each screen is for.
  2. **Phase 2 — Guided Simulated Scenario:** Hands-on APEX-style spotlight mission walking you through repairs, burn restocks, surplus packing, round-trip shopping verdicts, expansion planning, auto-assessed goals, planet scouting, and CX market browsing.
  - *Already synced?* Clicking **`TOUR`** safely saves & pauses your live company state first, runs Demo Mode in memory, and restores your exact live state automatically as soon as you finish or close the tour.
- **Built-In Floating Manual (`HELP` / `?`):** Click **`HELP`** in the top bar (or press **`?`**) anytime to open a standalone, searchable floating APEX window with categorized instructions, formulas, and tips for every feature.
- **Release History:** See [CHANGELOG.md](CHANGELOG.md) for detailed release notes on every version.

To connect your own Prosperous Universe account:

1. **Enable FIO in APEX** (if you haven't already):
   - Install the **FIO** browser extension (or **Refined PrUn** with FIO enabled) and log into Prosperous Universe so FIO captures your company state.
   - Log into the FIO web portal → **API Keys** → create a new key with **Allow Writes unchecked** (read-only).
2. **Enter your credentials in PrUn Ops:**
   - Click **`CONNECT FIO NOW`** in the welcome prompt (or **`SET`** in the top-right bar / press **`,`**).
   - Enter your **FIO Username** and **FIO Read-Only API Key**.
   - Select your **Exchange** (`AI1`, `CI1`, `NC1`, `IC1`, `CI2`, or `NC2`), **Ship Hold Cap** (default `500t / 500m³` for starter ships), and **Round-Trip Fuel** (`SF` / `FF` for your home planet ↔ CX route).
   - Click **`CONNECT & SYNC LIVE`** (or **`SAVE`** → **`SYNC`**).
3. **Automatic live base import:**
   - Your first live sync automatically detects your exchange, downloads balances, storage inventories, burn rates, ships, production queues, building/ship condition, and live CX prices, and imports all your active bases & live recipes into **`02. PLAN`**!
   - *(Optional)* Switch to **`04. FINDER`** (press **`4`**) and click **`SYNC 4,576 PLANETS`** once (~2 MB cached locally) to search all 4,576 planets offline.

> **Tips:**
> - Click the **`CX`** and **`SELL`** dropdowns in the top bar anytime to switch exchanges or pricing modes (`Bid` = instant sell to buy orders, `Ask` = sell orders, `Avg`, or `Mid`).
> - Whenever items are added to, removed from, or updated in **`06. TRIP`** while you are on another tab (e.g. adding restock items from `01. OPS` or `05. MARKET`), the **`06. TRIP`** tab subtly pulses amber until you switch to it.

---

## Screen-by-Screen Guide

You can switch screens by clicking the top tabs (`01. OPS` .. `06. TRIP`) or pressing keys **`1`**–**`6`**. Click any column header in analytical tables to sort ascending/descending (`▲` / `▼`).

---

### `01. OPS` — Live Operations, Burn & Repairs (Key `1`)

![01. OPS — Live Operations Dashboard](docs/screenshots/01_ops.png)

Your daily cockpit—everything happening across your live bases and fleet right now:

- **Top KPI Strip:**
  - **Spendable Cash:** Your liquid currency balance at your faction's CX (`AIC`, `CIS`, `NCC`, or `ICA`).
  - **Daily Net Profit:** Combined daily net profit of all plans marked *Include in Empire Rollup* in `02. PLAN`.
  - **Liquidation Value:** `Spendable Cash + Live Inventories (at Bid) + Active Empire Base CapEx`.
  - **Next Plan Funded:** How close your current cash is to affording the shopping list of the plan selected in `02. PLAN`.
- **`LIVE BURN, QUEUED INPUTS & SAFE-TO-SELL` (`XIT BURN`):**
  - Combines your live **workforce burn** (`WF`) and **live production line inputs** (`PROD`) parsed directly from your real in-game FIO queues.
  - **`Queued`:** In Prosperous Universe, *running* orders deduct inputs immediately, while *queued* orders leave inputs sitting in your Base Store until they start. This column tells you how much of your stock is already spoken for by queued orders—turning red (**`SHORT Q!`**) if stock drops below what your queue needs.
  - **`Safe Sell`:** How many units you can **safely ship out and sell right now** without starving your workers or stalling your queues. Locally-produced goods hold back a safety reserve (`7d` local workforce consumables + `max(Queued, 1d)` local production inputs); imported or net-deficit items always stay at `0`.
  - **`14d Buy` / `Buy Cost` + `+` button:** Flags net-imported materials running below a 14-day buffer. Click **`+`** on any row to open the shopping quantity picker (enter a custom amount or adjust with **`-100 / -10 / -1 / +1 / +10 / +100`**) and send it straight to **`06. TRIP`**.
- **`FLEET` (`FLT`):**
  - Live `SF` (STL) and `FF` (FTL) fuel gauges, jump count, flight ETA, and base fuel reserve.
  - Automatically displays any custom ship names you set in APEX (`FLT`), or click **`EDIT`** to set a local nickname directly in PrUn Ops.
- **`PRODUCTION LINES` & `REPAIRS` (Tabbed Tile):**
  - **`PRODUCTION LINES`:** Shows active vs. queued order counts and real efficiency per building line (highlights idle lines in red).
  - **`REPAIRS`:** Automatically tracks live **`Cond %`**, age in days, and estimated **`Due In`** days until **`80%`** condition for every building group and every ship. *(In PrUn, repair materials round up to whole units per building—so repairing at 95% wastes money; waiting until ~75–80% is optimal.)* When any asset drops to `≤80%`, the tab highlights in red and **`+ DUE → 06. TRIP`** adds the net missing repair materials (subtracting Base Store stock) straight into your shopping list.
- **`HAUL & FUEL CALCULATOR` (`HAUL`) & `LIVE STORAGE INVENTORIES` (`INV`):**
  - Click **`PACK SURPLUS`** to auto-load every **`Safe Sell > 0`** item from your Base Store (automatically skipping fuel, building prefabs, and imported consumables), **`+ BUY RESTOCK`** to send burn restocks to `06. TRIP`, or **`06. TRIP →`** to open the full round-trip planner.

---

### `02. PLAN` — Base Simulator & Expansion Planner (Key `2`)

![02. PLAN — Base Simulator](docs/screenshots/02_plan.png)

If you've never used PRUNplanner, think of **`02. PLAN`** as a **sandbox spreadsheet for designing bases before spending a single credit**. Every planet plot gives you **500 Area**; this screen lets you test building layouts, recipes, experts, and workforce luxuries to see exact profit, workforce balance, construction cost, and payback days.

- **Left Sidebar (`BASE PLANS` & `PLANET & MODIFIERS`):**
  - **Multiple Plans:** Keep one plan matching your **live base** (`☑ Include in Empire Rollup` checked—shown with a `●` dot) and **`CLONE`** it to test future expansions (e.g., `"Harmonia - Wave 2"` with *Include in Empire Rollup* unchecked so drafts don't inflate your live Empire KPIs).
  - **`RENAME`:** Type a new name in the amber box at the top of `PLANET & MODIFIERS` and press Enter or click `RENAME`.
  - **Modifiers:**
    - **CoGC Program (`AUTO`):** Uses the planet's live Chamber of Global Commerce bonus (`+25%` efficiency for the matching industry).
    - **Workforce Luxuries (`PWO`/`COF`, `REP`/`KOM`, `SC`/`ALE`):** Toggle luxury consumables on/off to see how workforce satisfaction (and building speed) changes versus consumable cost.
    - **Experts (`0–5`):** Automatically inferred & synced from your live FIO `/production` efficiency and condition whenever **`Auto-sync`** is enabled (or adjusted manually on drafts to simulate hiring industry experts from `+3.06%` to `+28.4%` efficiency).
    - **Planet Link:** Click the cyan planet fertility line under `PLANET & MODIFIERS` to open its floating **`PLI`** Inspector Buffer.
- **4 Simulator Sub-Tabs:**
  1. **`Buildings / Recipes`:**
     - Add buildings using the type-to-search box (`FRM`, `FP`, `HB1`, `RIG`, etc.) and adjust counts with `-` / `+`. The table shows exact `Area`, `Workforce`, `Eff %`, `Rev/d`, `Inputs/d`, `Repair/d` (180-day amortized), **`Net/d`**, **`ROI` payback**, and **`CapEx`**.
     - **`Active Recipe Mix`:** Check **`Auto-sync`** (or click **`SYNC LIVE`**) on a live base plan to pull your real running & queued recipes from FIO `/production` automatically. Manually adding/removing/adjusting weights (`W:`) pauses auto-sync on that plan so your what-if tweaks are never overwritten.
     - **`Net Daily I/O`** (bottom right): Instant summary of what the base exports (green) and must import (yellow/red) every day.
  2. **`Material I/O`:** Full breakdown of Produced/d, Consumed/d, Workforce Burn/d, Net/d, Net Value/d, and daily shipping tonnage.
  3. **`Shopping List`:** Exact construction materials (`MCG`, `BBH`, `BSE`, `BDE`, `BTA`, plus any harsh-planet environmental mats like `AEF`/`SEA`/`INS`/`BL`) needed to build the plan:
     - **`Diff vs Live Base`:** Only shows materials for *new* buildings you haven't built yet.
     - **`Subtract Owned Inventory`:** Subtracts prefabs already sitting in your Base Store/Warehouses.
     - Click **`+ SEND ALL TO 06. TRIP`** (or per-row **`+ SHOP`**) to add the construction list directly to your next shopping trip!
  4. **`Compare Plans`:** Side-by-side comparison of all your plans showing **`Δ Profit/d`** and **`Marg. ROI`** (how many days an expansion pays back its *additional* CapEx).

---

### `03. EMPIRE` — Empire Balance, Goals & Growth Log (Key `3`)

![03. EMPIRE — Empire Rollup, Goals & Daily Log](docs/screenshots/03_empire.png)

Zooms out across **all** plans marked *Include in Empire Rollup*:

- **`EMPIRE MATERIAL BALANCE` (`EMP IO`):** Combined net daily exports and imports across your entire empire. Click **`+14d`** on any `IMPORT` row to send a 14-day supply straight to **`06. TRIP`**.
- **`GOALS & EXPANSION ROADMAP` (`GOALS`):**
  - **Active & Fulfilled In-Game Contracts (`CONTR`):** Live active contracts from FIO (`CLOSED` / `PARTIALLY_FULFILLED` / `OPEN`) are pinned at the top of **`Active`** with a cyan accent stripe, **`CONTR`** badge, due countdown, and condition progress bar. Once fulfilled in-game, contracts automatically move to the **`Completed`** tab. Click any contract row (or **`CONTD ↗`**) to inspect real in-game PrUn conditions and click planet/material pills to jump directly to **`04. FINDER`** or **`05. MARKET`**.
  - Click **`AUTO-ASSESS (≤10)`** whenever you want PrUn Ops to analyze your live FIO state and generate up to 10 prioritized goals (fuel reserves, consumable buffers, idle queues, best-ROI next building, War Chest targets, Base #2 milestones). Completed green goals (`Ready ✓`) are **never** removed by `AUTO-ASSESS` — they remain until you explicitly click **`✓ ACK`** or **`×`**.
  - Click **`SUGGEST`** to review individual advisor recommendations before adding them, or add custom goals manually.
  - **Universal Live Updates:** Every advisor-generated goal updates automatically every time you press **`R`** — numeric metrics (`AIC`, `AIC/d`, `Area`, `Bases`, fuel reserves, burn buffers, housing, queues) display live fractional progress bars and refreshed telemetry labels, and operational milestones (including Experts, Repairs, Luxuries, Settler Tier, and Corp/PRO) automatically flip to green **`100% · Ready ✓`** as soon as resolved in-game.
  - **Click Any Goal Row:** Opens a floating **`GOAL`** Inspector Buffer showing the full untruncated title, complete rationale notes, live telemetry breakdown, and quick **`✓ ACK`** / **`EDIT`** / **`DELETE`** buttons.
  - Once a goal is finished, click **`✓ ACK`** to archive it into the **`Completed`** sub-tab (you can restore it anytime).
- **`DAILY METRICS & GROWTH LOG` (`LOG`):**
  - Type an optional note (e.g. `Built Wave 1 (+1 HB1, +2 FRM)`) and click **`+ LOG SNAPSHOT`** to record timestamped Cash, Liquidation Value, Net Worth `Δ`, Cashflow/d, Area, Pioneers, Satisfaction, and CoGC over time.

---

### `04. FINDER` — Galaxy Planet Finder (Key `4`)

![04. FINDER — Galaxy Planet Finder](docs/screenshots/04_finder.png)

Scouting your second (or tenth) base without juggling spreadsheets:

1. Click **`SYNC 4,576 PLANETS`** once to build the compact local galaxy cache.
2. Filter by:
   - **Planet name or ID** (`Harmonia`, `ZV-896b`, etc.)
   - **Resource deposit + minimum %** (e.g. `FEO`, `H2O`, `LST`, `O`)
   - **Max Jumps** from your currently selected CX hub (`AI1`, `CI1`, `NC1`, `IC1`, `CI2`, `NC2`)—calculated via exact star-system BFS!
   - **Active CoGC** program, **`Fertile`** only, or **`Normal Env`** only *(Normal Env planets require no extra environmental construction materials—just `MCG`, saving huge early CapEx)*.
3. Click any planet row to inspect its gravity/temperature/pressure, extra build requirements, and extractable resource chips at the bottom—then click **`+ PLAN`** / **`+ PLAN BASE HERE`** to jump straight into **`02. PLAN`** with that planet pre-configured!

---

### `05. MARKET` — Recipe Profit Leaderboard & CX Browser (Key `5`)

![05. MARKET — Recipe Profit Leaderboard](docs/screenshots/05_market.png)

Helps you decide **what is actually profitable to manufacture** on your exchange right now:

- **`Recipe Net-Profit Leaderboard`:**
  - Ranks all **404 recipes** by **`Net/Area`** (daily profit divided by building plot area—the most important metric in PrUn because every base is capped at 500 Area!).
  - **`Net/d`** already deducts input costs, workforce consumables, and 180-day building repair amortization.
  - Filter by item/recipe search, **`Bld`** (type-to-search e.g. `FRM`, `FP`, `BMP`), workforce **`Tier`** (`PIO`, `SET`, `TECH`, `ENG`, `SCI`), **`Liquid Only`** (hides illiquid items with inflated fake prices and zero buyers), and custom **`Eff%`** (e.g. `121` to test a `+25%` CoGC planet!).
- **`CX Market Browser`:**
  - Search all **370 materials** for live `Ask`, `Bid`, `Avg`, bid/ask `Spread %`, `Supply`, and `Demand`, with a **`+ SHOP`** button on every row to pick a custom or **`-100 / -10 / -1 / +1 / +10 / +100`** amount straight into **`06. TRIP`**.

---

### `06. TRIP` — Round-Trip Haul & Shopping Planner (Key `6`)

![06. TRIP — Round-Trip Haul & Shopping Planner](docs/screenshots/06_trip.png)

Every flight to the CX burns real fuel (`SF` + `FF`). **`06. TRIP`** evaluates your **outbound exports** and **return shopping list** together so you know whether a flight is worth the fuel—and how much you can afford and carry back:

- **Top Round-Trip KPIs & Cash Ledger:**
  - **`TRIP VERDICT`:** Automatically evaluates both legs together:
    - **`WORTH IT`** (green): Fits both holds, fits your budget, and round-trip fuel is **`≤ 10%`** of total round-trip cargo value (`Sell + Shop`).
    - **`OK TRIP`** (yellow): Fuel is **`10%–20%`** of cargo value—fine when you need a restock.
    - **`WAIT / SMALL`** / **`SMALL TRIP`** (red): Fuel overhead is high—wait for more surplus or combine with a return shopping run.
    - **`OVER BUDGET`** / **`OVER HOLD`** (red): You're short on cash or over `500t / 500m³`.
  - **`BUYING POWER AT CX`:** `Current Cash + Outbound Sales` — selling your exports on arrival immediately increases the cash you can spend on your return shopping list!
  - **`RETURN HEADROOM`:** Shows exactly how much extra budget (`AIC`), weight (`t`), and volume (`m³`) you still have left on the return leg.
- **Left (`HAUL OUT`):** Click **`PACK SURPLUS`** to load all safe-to-sell base stock, or enter custom amounts / step by **`-100 / -10 / -1 / +1 / +10 / +100`** on both the manual add bar and every cargo row.
- **Right (`SHOP IN`):**
  - Build your shopping list with one-click buttons (**`+ BURN RESTOCK`**, **`+ PLAN BUILD`**, **`+ BASE FUEL`**, **`+ REPAIRS`**), the manual add bar, or **`+` / `+ SHOP` / `+14d`** buttons anywhere in the app — every shopping input supports typing a custom amount or stepping by **`-100 / -10 / -1 / +1 / +10 / +100`** (both in the add popup and inline on every shopping list row).
  - Each row's **`Fit`** column shows live **`OK`**, **`OVER CASH (max N)`**, or **`OVER HOLD (max N)`** in priority order (**`FUEL → BURN → REPAIR → BUILD / MANUAL`**).
  - Click **`FIT BUDGET & HOLD`** to automatically scale your shopping list down to the exact maximum you can afford and fit in your ship!
- **Multi-Leg Flight Planner & Interactive Galaxy Map (`FLIGHT PLANNER & MAP` sub-tab):**
  - Click **`→ OPEN IN FLIGHT PLANNER`** from `CX Quick Trip` (or switch directly to the **`FLIGHT PLANNER & MAP`** sub-tab) to plan multi-stop itineraries across bases, CX stations, warehouses, and planets.
  - **Real FIO Ship Capacities & Parsec Routing:** Selects live FIO ships (with exact cargo hold, `SF`/`FF` tank capacities, ship volume, flow rate, and optional live cargo/fuel) or Starter / WCB / VCB / LCB / Custom presets, routing every leg via Dijkstra over real 3D parsec coordinates (`systems.json`).
  - **Per-Stop Manifests & Fuel/Hold Simulation:** Schedule `LOAD`, `UNLOAD`, `BUY`, `SELL`, `REFUEL_SF`, and `REFUEL_FF` per stop with base-store stock checks, **`⚡ OPTIMIZE ROUTE`** (exact Held-Karp solver with Start/End lock, Min Fuel vs Min Jumps, and pickup-before-dropoff ordering — still manually reorderable anytime), 1-click **`+ FILL NEEDED FUEL`**, **`+ CONTRACT`** import, **`→ DROP`** cargo pairing, per-leg `SF`/`FF` manual overrides, and reusable saved routes in `flights.json`.
  - **Zoomable Galaxy Map:** Pan & zoom smoothly from full Galaxy view down to Region labels and System orbital rings showing planets and CX stations. **`FOCUS LEG`** mode dims other legs and draws sharp outlined directional chevrons along curved Bezier arcs, hollow rings (`○`) mark jump-through transit systems, and the clickable **`RUN:`** bar toggles **`FOCUS LEG` / `ALL LEGS`** or jumps straight to any leg. Double-click any system to zoom in or click to add a stop directly.

---

### Floating APEX Inspector Buffers & Built-In Manual (`HELP`)

Just like real **APEX** in Prosperous Universe, almost every item and asset across PrUn Ops can be clicked to open a standalone, non-modal floating **Inspector Buffer** window with recursive supply-chain drill-down and **`← BACK`** navigation history:

![Floating APEX Inspector Buffer — MAT COF](docs/screenshots/07_inspector.png)

- **`CONTD`** *(click any cyan `CONTR` row in `03. EMPIRE` Active or Completed)*: Authentic in-game PrUn contract conditions (`Explore <planet>`, `Pick up N × MAT`, `Deliver`, `Provide/Deliver shipment`, `Receive/Pay`, `Fulfill a faction contract`) with `Requires #N` dependency tags and clickable pills that jump straight to **`04. FINDER`** (selected on that planet), **`05. MARKET`** (filtered to that material), **`01. OPS`**, or **`02. PLAN`**, plus `+ SHOP` on player delivery/provision obligations.
- **`GOAL`** *(click any Active or Completed goal row on `03. EMPIRE`)*: Full untruncated title, full notes/rationale, live progress bar, ETA, live telemetry context, and quick **`✓ ACK & ARCHIVE`** / **`EDIT GOAL`** / **`DELETE`** controls.
- **`MAT`** *(click any square material chip anywhere in the app)*: Weight/volume, live CX Order Book (`Ask`/`Bid`/`Avg`/`Spread`/`Supply`/`Demand`/`Traded`), live Base Burn & Safe-Sell (`+ ADD 14d TO TRIP`), Holdings across bases/warehouses/ships, Produced By & Used In recipes (with clickable chips!), **`05. MARKET ↗`** jump, and quick **`-100/-10/-1/+1/+10/+100`** **`+ BUY IN 06. TRIP`** / **`− REMOVE FROM TRIP`** / **`+ SELL IN HAUL OUT`** actions.
- **`BLD`** *(click any square building chip or building repair row)*: Plot area, industry expertise, workforce, Base CapEx, 180d Repair/day, live condition & repair mats, Construction Materials, and Production Recipes.
- **`SHP`** *(click any ship row in `01. OPS` `FLEET` or `REPAIRS`)*: Location/ETA, `SF`/`FF` fuel, condition/age/due days, inline local nickname `SAVE`, live Cargo Hold chips, and Repair Materials.
- **`PLI`** *(click planet subtitle in `02. PLAN`, or double-click / **`OPEN BUFFER`** in `04. FINDER`)*: Jumps, `NORMAL ENV`/`HARSH ENV`, COGC, fertility/G/T/P, clickable Resource Deposits & Environmental Mats, **`OPEN IN 04. FINDER ↗`**, and **`+ CREATE BASE PLAN`**.

Click **`HELP`** in the top bar (or press **`?`**) anytime to open the floating, searchable **Help & Feature Guide** window with 9 categorized sections and embedded screen snippets:

![Floating APEX Help & Feature Guide](docs/screenshots/08_help.png)

---

## Recommended Daily Workflow

1. **Press `R` (`01. OPS`):** Sync FIO. Check `XIT BURN` for red/yellow items, check `PROD` for idle queues, and glance at the `REPAIRS` tab for any `≤80%` alerts.
2. **Pack & Plan (`06. TRIP`):** Click **`PACK SURPLUS`** + **`+ BURN RESTOCK`** (and **`+ BASE FUEL`** / **`+ REPAIRS`** / **`+ PLAN BUILD`** as needed). Fly once **`TRIP VERDICT`** turns **`WORTH IT`** (or **`OK TRIP`** if a consumable is running low).
3. **Simulate Next Upgrade (`02. PLAN`):** Clone your live plan, test adding buildings, verify `Shopping List` & `Compare Plans` ROI, and send prefabs to `06. TRIP` when funded.
4. **Log Milestones (`03. EMPIRE`):** Acknowledge completed goals (`✓ ACK`) and click **`+ LOG SNAPSHOT`** after builds or big hauls to watch your Net Worth climb.

---

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| `1` – `6` | Switch APEX screens (`01. OPS` .. `06. TRIP`) |
| `R` | Sync live FIO telemetry & CX prices |
| `Ctrl++` / `Ctrl+-` / `Ctrl+0` | Zoom UI in, out, or reset to `100%` (saved automatically) |
| `F11` | Toggle full screen |
| `/` | Focus search (`04. FINDER`, `05. MARKET`, or `06. TRIP`) |
| `N` | Create a new base plan |
| `A` | Open Game-State Goal Advisor (`SUGGEST`) |
| `,` | Open resizable Settings window |
| `?` | Toggle floating Help & Feature Guide window (click any screenshot to enlarge) |
| `Esc` | Close active dialog/window/lightbox or unfocus active text/search box |
| `Q` / `Ctrl+Q` | Quit |

*(Use the top **`File` / `View` / `Tools` / `Help`** menu bar for quick access, and hover over any column header, KPI card, or toolbar button for an APEX tooltip.)*

---

## Headless CLI Mode

`prunops` can also run without a GUI (useful for scripts or quick terminal checks):

```bash
prunops --status           # Print cached company KPIs
prunops --sim              # Print simulation summary for all saved plans
prunops --advise           # Print live game-state goal recommendations
prunops --assess           # Generate up to 10 goals from live state
prunops --sim --json       # Machine-readable JSON output
```

---

## Local Data Storage

All personal files and caches live locally (never inside the git repo):
- **Windows:** `%LOCALAPPDATA%\prunops\`
- **Linux:** `~/.local/share/prunops/`
- **macOS:** `~/Library/Application Support/prunops/`

Files stored: `settings.json`, `plans.json`, `goals.json`, `metrics.json`, `haul.json`, `shopping.json`, and `cache/` (FIO snapshots + galaxy index).

## Bugs & Feature Suggestions

Found a bug or have an idea? Open **`Help → Report Bug / Suggest Feature...`** (or click **`FEEDBACK`** inside the **`HELP`** window) to launch a structured GitHub Issue form with your app version, OS, and sanitized system info pre-filled (**zero FIO keys or company data** are ever included). You can also browse and upvote existing reports directly at **[github.com/raqune89/prunops/issues](https://github.com/raqune89/prunops/issues)**.

## License

MIT — see [LICENSE](LICENSE).
