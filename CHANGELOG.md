# Changelog

All notable changes to **PrUn Ops (`prunops`)** are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/).

---

## [0.3.0-dev.5] - 2026-12-23

### Changed
- Minor code comment bump published ahead of local `TEST PrUn Ops` (`0.3.0-dev.4`) to verify the live 1-click Linux **`UPDATE NOW`** SHA-256 self-updater and unified multi-OS GitHub Release.

---

## [0.3.0-dev.4] - 2026-12-23

### Added
- **1-Click Linux Auto-Update (`UpdateChecker` + Multi-OS GitHub Actions):**
  - Added a `linux-release` (`archlinux:latest`) job and unified `publish-release` job to `.github/workflows/release.yml`, publishing Windows Installer, Windows Portable `.zip`, Linux `x86_64` binary, and unified `SHA256SUMS.txt` in one release.
  - Clicking **`UPDATE NOW`** on Linux now downloads the Linux binary + `SHA256SUMS.txt` (supporting authenticated API asset downloads & S3 redirects on private `raqune89/prunops-dev`), verifies the SHA-256 checksum, atomically replaces the running executable, and relaunches straight into the new version (showing **What's New**).

---

## [0.3.0-dev.3] - 2026-12-23

### Changed
- Minor code comment bump published ahead of local `TEST PrUn Ops` (`0.3.0-dev.2`) to verify the live in-app Dev Update Checker on Linux and Windows.

---

## [0.3.0-dev.2] - 2026-12-23

### Added
- **Dev-Channel Pre-Release Update Checker (`UpdateChecker`):**
  - Dev builds (`PRUNOPS_DEV_BUILD`) now check `raqune89/prunops-dev` pre-releases (using `PRUNOPS_DEV_GITHUB_TOKEN`, `GITHUB_TOKEN`, `gh auth token`, or non-interactive `git credential fill` when available) while Production continues checking public `raqune89/prunops/releases/latest`.
  - Upgraded `UpdateChecker::isNewerVersion()` to full SemVer 2.0 pre-release comparison (`0.3.0 > 0.3.0-dev.10 > 0.3.0-dev.2`).

---

## [0.3.0-dev.1] - 2026-12-23

### Added
- **Multi-Leg Flight Planner (`06. TRIP → FLIGHT PLANNER & MAP`):**
  - Evolved `06. TRIP` into two integrated sub-tabs (`CX QUICK TRIP` default | `FLIGHT PLANNER & MAP`) with zero duplication and a 1-click **`→ OPEN IN FLIGHT PLANNER`** bridge.
  - Full multi-stop itinerary builder persisted atomically to `flights.json` (save, clone, rename, delete reusable route templates).
  - Real FIO ship telemetry parsing (`StoreId`, `StlFuelStoreId`, `FtlFuelStoreId`, `WeightCapacity`, `VolumeCapacity`, exact `SF`/`FF` tank limits, `OperatingEmptyMass`, `Volume`, `StlFuelFlowRate`, and live cargo hold items), plus Starter / WCB / VCB / LCB / Custom ship presets.
  - Real 3D parsec Dijkstra routing (`GalaxyIndex::findRoute()` using `systems.json` `PositionX/Y/Z / 12.0`, matching FIO `FtlDistance` exactly) and calibrated per-leg `SF` / `FF` burn estimates with clickable manual overrides.
  - Per-stop `LOAD`, `UNLOAD`, `BUY`, `SELL`, `REFUEL_SF`, and `REFUEL_FF` manifests using `QtyStepper`, live On-Board Cargo ledger, **`+ CONTRACT`** active shipping/delivery contract import, **`+ FILL NEEDED FUEL`**, **`LOAD SURPLUS`**, **`UNLOAD ALL` / `SELL ALL`**, **Base Stock Reality Checks**, and 1-click **`→ DROP`** cargo pairing to the next stop.
  - **`⚡ OPTIMIZE ROUTE` Solver (`FlightEngine::optimizeRoute()`):** Exact Held-Karp bitmask DP solver (with greedy fallback for >12 free stops) supporting locked Start stop, Open-ended / Return-to-Start / locked End stop, **Min Fuel (`FF / pc`)** vs **Min Jumps**, live Before-vs-Optimal savings preview, and automatic **pickup-before-dropoff precedence** (while keeping full manual `↑` / `↓` reordering afterwards).
- **Interactive Zoomable Galaxy Map (`GalaxyMapView.qml`):**
  - Pan/drag and cursor-anchored zoom across 3 semantic levels: full **Galaxy**, **Region** (with viewport-culled labels & leg summary pills), and **System** close-up orbital rings displaying planets & CX stations.
  - Renders active multi-leg routes as curved non-overlapping Bezier arcs with **Focus Leg** clarity mode (`FOCUS LEG` / `ALL LEGS` toggle), crisp dark-outlined tangent chevrons showing flight direction, hollow transit rings (`○`) for jump-through systems, numbered clickable Stop pins, status coloring (clear/tight/blocked), live ship markers, base/CX rings, an interactive bottom-right **`RUN:`** leg legend, and an **`ALL ROUTES`** toggle to compare saved flights visually.
  - Clicking any star system opens its **System Drawer** with 1-click **`+ STOP`** and **`ZOOM`** controls; search box jumps straight to any CX, system, or planet.

---

## [0.2.0] - 2026-12-23

### Added
- **Custom APEX-Styled Windows Installer Artwork:** Added bespoke high-DPI APEX wizard branding (`wizard_sidebar.bmp`, `wizard_small.bmp`, plus cyan Dev variants) and updated welcome/finish copy matching the PrUn Ops aesthetic.
- **In-App Bug Report & Feature Suggestion Dialog (`FeedbackDialog.qml`) + GitHub Issue Forms:**
  - Added structured GitHub Issue Forms (`.github/ISSUE_TEMPLATE/bug_report.yml`, `feature_request.yml`, and `config.yml`) with blank issues disabled and quick links to browse/upvote existing reports.
  - Accessible via **`Help → Report Bug / Suggest Feature...`** and the **`FEEDBACK`** button inside the Help window — opens the matching GitHub form pre-filled with your exact app version, OS, and sanitized diagnostics (`COPY DIAGNOSTICS`), with zero FIO keys or company data ever included.
- **Distinct Dev Track Branding & Isolation:** Added a dedicated cyan/emerald Dev icon (`share/prunops-dev.svg`, `prunops-dev.ico`, `prunops-dev.rc`), a top-bar cyan **`DEV`** status badge, a separate Windows `AppId`, and an isolated `%LOCALAPPDATA%\prunops-dev\` data directory so Dev and Production installs can coexist cleanly side-by-side.

### Changed
- **Unified Single-Source-of-Truth Cross-OS Versioning:** Centralized versioning in `CMakeLists.txt` (`PROJECT_VERSION` + `PRUNOPS_VERSION_SUFFIX`), exposed via `backend.appVersion` so Linux and Windows builds always report identical versions.

---

## [0.1.2] - 2026-12-22

### Added
- **Windows Installer & Clean Portable Package (`prunops-windows-x64-setup.exe` & `prunops-windows-x64.zip`):**
  - Added an **Inno Setup 6** Windows Installer built automatically in GitHub Actions (alongside the portable `.zip`), with `SHA256SUMS.txt` checksums and GitHub Build Provenance attestations for both.
  - Installs per-user by default (no admin UAC required, optional All Users), creates Start Menu & optional Desktop shortcuts, registers in Windows Installed Apps with the embedded multi-resolution PrUn Ops hexagon icon (`share/prunops.ico`), and **upgrades in-place cleanly** while always preserving all user data in `%LOCALAPPDATA%\prunops\`.
  - Reorganized the extracted portable folder so the top level contains only **`prunops.exe`** (a tiny zero-dependency native launcher), **`README.md`**, **`CHANGELOG.md`**, **`LICENSE`**, and a tidy **`runtime/`** folder holding all Qt 6 DLLs, plugins, QML modules, `qt.conf`, and `prunops-app.exe`.
  - Added an automated **Bare-Windows Isolated Smoke Test** in CI (with MSYS2 stripped from `PATH`) to verify clean Windows 11 startup on every release.
- **In-App GitHub Auto-Updater & Post-Update Changelog (`UpdateChecker`, `UpdateDialog.qml`, `ChangelogDialog.qml`):**
  - Automatically checks GitHub Releases on launch (toggleable in **Settings**) or on demand via **`Help → Check for Updates...`**.
  - Prompts with `Installed → Latest` versions, scrollable release notes, a direct clickable GitHub Release link, **`UPDATE NOW`**, **`SKIP VERSION`**, and **`LATER`** (plus a clickable amber **`UPDATE vX.Y.Z ↗`** status-bar badge if deferred).
  - On Windows, **`UPDATE NOW`** downloads `SHA256SUMS.txt` and `prunops-windows-x64-setup.exe` with live progress, verifies the cryptographic SHA-256 checksum before execution, upgrades in-place, and relaunches automatically.
  - Automatically displays a **"What's New" Changelog** dialog once after upgrading to a newer version (also viewable anytime via **`Help → Release Notes / Changelog`**).
- **Frameless Floating APEX Windows (`InspectorWindow.qml`, `HelpWindow.qml`, `SettingsWindow.qml`):**
  - Removed native OS window frames (minimize/maximize/close chrome) from all floating windows so they look and feel like authentic in-game APEX buffers, with smooth header drag-to-move and edge/corner resizing (`FramelessEdges.qml`).
- **Floating APEX Inspector Buffers (`CONTD`, `GOAL`, `MAT`, `BLD`, `SHP`, `PLI`):**
  - Click almost any contract, goal, commodity chip, building chip, ship, repair row, or planet across the app to open a non-modal floating APEX buffer with recursive supply-chain drill-down and **`← BACK`** navigation history.
  - **Active & Fulfilled In-Game Contracts (`CONTR` / `CONTD`):** Syncs live FIO contracts (`GET /contract/allcontracts/{UserName}`); pins active contracts (`CLOSED`, `PARTIALLY_FULFILLED`, `OPEN`) at the top of **`03. EMPIRE`** with a cyan accent stripe and auto-moves `FULFILLED` contracts to **`Completed`**. Matches real in-game PrUn condition phrasing (`Explore <planet>`, `Pick up`, `Deliver`, `Provide/Deliver shipment`, `Receive/Pay`, `Fulfill a faction contract`) with `Requires #N` dependencies and clickable deep-links straight to **`04. FINDER`**, **`05. MARKET`**, **`01. OPS`**, or **`02. PLAN`**.
- **Standard APEX Menu Bar (`File`, `View`, `Tools`, `Help`) & Persistent UI Zoom:**
  - Added a slim APEX-styled top menu bar with **`View → Zoom In (Ctrl++)` / `Zoom Out (Ctrl+-)` / `Reset Zoom 100% (Ctrl+0)`** (saved in `settings.json`, `75%–150%`), **`Full Screen (F11)`**, **`File → Open Local Data Folder`**, **`Tools`** shortcuts, and **`Help`** actions.
- **Resizable Standalone Settings Window (`SettingsWindow.qml`):**
  - Replaced the cramped modal Settings dialog with a spacious, frameless, resizable floating APEX window organized into **FIO**, **CX**, **Fleet**, and **UI Zoom / Updates / Data Folder** cards, with a Show/Hide API key toggle and separate **`SAVE`** / **`SAVE & SYNC`** buttons.
- **Illustrated Built-In Help Manual (`HelpWindow.qml`) with Click-to-Enlarge Lightbox:**
  - Standalone searchable APEX documentation window (`HELP` / `?`) with 9 categorized sections, full-resolution **1280×764** screenshots, and a click-to-enlarge **Zoom Lightbox** (`100% ACTUAL SIZE` / `FIT TO WINDOW`).
- **Universal Custom & Stepper Controls (`QtyStepper.qml`, `ShoppingQtyPopup.qml`):**
  - Everywhere you can add an item to the **`06. TRIP`** shopping list (`01. OPS`, `02. PLAN`, `03. EMPIRE`, `05. MARKET`, `06. TRIP`, `CONTD`, `MAT` Inspector) — as well as **Outbound Cargo (`HAUL OUT`)** and every row on **`06. TRIP`** — you can now enter any custom quantity or step by **`-100 / -10 / -1 / +1 / +10 / +100`** with live CX cost, hold weight/volume, and current trip total preview.
- **APEX Hover Tooltips (`ApexTip.qml`):**
  - Added concise dark APEX tooltips across KPI cards, analytical column headers on all 6 screens, and toolbar buttons.
- **Automatic Live Expert Detection & Sync (`SimulationEngine::inferLiveExpertsForPlanet`):**
  - Automatically infers active in-game Expert levels (`0`–`5`) directly from FIO `/production` `Efficiency` & `Condition`, syncing **`02. PLAN`** experts and resolving **`Expert`** goals automatically on **`03. EMPIRE`**.
- **Safe Save & Restore for Interactive Tour on Synced Accounts:**
  - Starting the Guided Tour after syncing your real company snapshots your full live state, runs Demo Mode strictly in memory (zero disk writes), and restores your exact live workspace automatically on exit.

### Changed & Fixed
- **Fixed Windows 11 Silent Launch (`qt.conf` & Diagnostics):** Added `runtime/qt.conf` (`Plugins = plugins`, `QmlImports = qml`), explicit bundled `qml/` import path registration, and a native Windows `MessageBoxW` + `%LOCALAPPDATA%\prunops\startup-error.log` fallback so startup can never fail silently.
- **Fixed Top Bar Company Code (`—` → `OPTC`):** Bound top-bar company badge directly to live `backend.companyCode` and emitted `settingsChanged()` on every FIO sync so the company ticker displays immediately even if left blank during setup.
- **Universal Auto-Updating Advisor Goals & Preserved Completed Goals:** Removed the hardcoded `checkKey` prefix allowlist so every advisor goal tracks live progress automatically on sync (fuel, burn buffers, housing, queues, experts, repairs, luxuries, Settler tier, Base #2), and green completed goals (`100% · Ready ✓`) are never removed by **`AUTO-ASSESS (≤10)`** until you explicitly click **`✓ ACK`** or **`×`**.
- **Focused `06. TRIP`-Only Tab Pulse:** Removed unfocused tab flashing from `02. PLAN` and `03. EMPIRE`; **`06. TRIP`** now pulses amber strictly when items are added, removed, or changed in quantity while unfocused.
- **Cleaner Navigation & Input Polish:** Removed the redundant top-bar **`TOUR`** button (available via `Help → Interactive Guided Tour` and `HELP`), fixed `ApexInput` vertical alignment across all text/search fields, and scoped `Escape` shortcuts cleanly across all floating windows.

---

## [0.1.1] - 2026-12-21

### Added
- **Clean-Slate First Install:** Fresh installs start completely blank with zero pre-loaded company data, plans, goals, or automatic `.env` import. Existing user profiles auto-migrate cleanly without showing first-run setup prompts.
- **First-Sync Auto-Import:** Your first live FIO sync automatically detects your faction's CX exchange and imports your active bases, buildings, and live recipes into **`02. PLAN`**.
- **Two-Phase APEX Spotlight Walkthrough & In-Memory Demo Mode:**
  - **Phase 1 — Quick Screen Overview (`OVERVIEW 1/6`–`6/6`):** Non-interactive showcase of all 6 tabs explaining what each screen is used for.
  - **Phase 2 — Guided Simulated Scenario (`SCENARIO 1/10`–`10/10`):** Hands-on interactive mission using in-memory **Demo Logistics Corp (`DEMO`)** data (zero disk writes) with strict interaction locking, collision-free box placement, and a draggable `⋮⋮` header bar.
  - Pre-populated Demo Mode **`05. MARKET`** catalog (35 commodities and 21 real recipes across `FRM`, `FP`, `PP1`, `BMP`, `SME`, `INC`, and `REF`) with realistic liquidity.
- **Burp Suite-Style Unfocused Tab Pulse:** Whenever an unfocused tab updates in the background (e.g., queuing `COF` restock or packing surplus on `01. OPS` updates `06. TRIP`), that tab subtly pulses amber until you switch to it.
- **Windows Release Integrity:** Added `SHA256SUMS.txt` checksums and GitHub Build Provenance attestation (`actions/attest-build-provenance`) to the Windows release workflow.

### Changed
- **Cleaner Goal Rows (`03. EMPIRE`):** Removed the redundant manual **`+`** increment button on active goals since all auto-linked and advisor-monitored goals update automatically on FIO sync (use **`EDIT`** for manual adjustments and **`✓ ACK`** to archive completed goals).

---

## [0.1.0] - 2026-12-20

### Added
- **Initial Public Release of PrUn Ops (`prunops`):** Standalone, cross-platform C++17 / Qt 6 Quick Prosperous Universe base planner and live operations center styled after the native **APEX** interface.
- **`01. OPS` — Live Operations Dashboard:** Spendable Cash / Daily Net Profit / Liquidation / Next Plan Funded KPIs, `XIT BURN` combining live workforce burn with real FIO `/production` queued inputs (`Queued`, `SHORT Q!`, `Safe Sell`, `14d Buy` + `+`), Fleet fuel & ship naming (`EDIT`), tabbed `PRODUCTION LINES | REPAIRS` automated ≤80% condition tracker (`+ DUE → 06. TRIP`), quick `PACK SURPLUS`, and live square-chip storage inventories.
- **`02. PLAN` — Base Simulator & Expansion Planner:** Built-in PRUNplanner replacement with building autocomplete, live FIO recipe `Auto-sync`, plan cloning & inline `RENAME`, `Material I/O`, net `Shopping List` (`Diff vs Live Base`, `Subtract Inventory`, `+ SEND ALL TO 06. TRIP`), and `Compare Plans` with Marginal ROI payback.
- **`03. EMPIRE` — Multi-Base Rollup, Goals & Growth Log:** Combined `EMP IO` net material balance with `+14d` shopping buttons, `AUTO-ASSESS (≤10)` live goal generator, `Completed` goal archive (`✓ ACK`), and timestamped Daily Metrics & Net Worth Δ Log.
- **`04. FINDER` — Galaxy Planet Scout:** Offline-cached 4,576-planet FIO index with exact BFS jump distances from your CX, resource concentration / fertility / `Normal Env` / COGC filters, and one-click `+ CREATE PLAN`.
- **`05. MARKET` — Market & Recipe Explorer:** 404-recipe `Net/Area` profitability leaderboard (accounting for inputs, workforce burn, and 180-day building repairs) with `Liquid Only` filter, plus live `CX Market Browser` with `+10` quick-buy to `06. TRIP`.
- **`06. TRIP` — Round-Trip Haul & Shopping Planner:** Paired outbound sales (`HAUL OUT`) and return shopping (`SHOP IN`), `Buying Power at CX`, `TRIP VERDICT` (`WORTH IT` fuel-to-cargo threshold), smart fill buttons (`+ BURN RESTOCK`, `+ PLAN BUILD`, `+ BASE FUEL`, `+ REPAIRS`), and priority-ordered `FIT BUDGET & HOLD`.
- **Polish & Packaging:** Clickable column sorting across analytical tables, global outside-click / `Escape` text-field unfocus, automated Linux & Windows CI tests, portable Windows `.zip` GitHub Release workflow, and full README with screenshots.
