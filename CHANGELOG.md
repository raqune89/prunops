# Changelog

All notable changes to **PrUn Ops (`prunops`)** are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/).

---

## [0.1.6] - 2026-12-22

### Added
- **Windows Installer (`prunops-windows-x64-setup.exe`):** Added an Inno Setup 6 Windows installer built automatically in GitHub Actions alongside the portable `.zip` (both with `SHA256SUMS.txt` and GitHub Build Provenance attestation). Installs per-user by default with Start Menu & optional Desktop shortcuts, registers in Windows Installed Apps, and **upgrades in-place cleanly** without touching your saved data in `%LOCALAPPDATA%\prunops\`.
- **Standard APEX Menu Bar (`File`, `View`, `Tools`, `Help`) & Persistent UI Zoom:**
  - Added a slim APEX-styled menu bar across all platforms with **`View → Zoom In (Ctrl++)` / `Zoom Out (Ctrl+-)` / `Reset Zoom 100% (Ctrl+0)`** (saved in `settings.json`, `75%–150%`), **`Full Screen (F11)`**, **`File → Open Local Data Folder`**, **`Tools`** shortcuts, and **`Help → Interactive Guided Tour / About`**.
- **Resizable Standalone Settings Window (`SettingsWindow.qml`):** Replaced the cramped modal Settings dialog with a spacious, resizable floating APEX window (`640 × 620`, scrollable body) with categorized **FIO**, **CX**, **Fleet**, and **UI Zoom / Data Folder** cards plus a Show/Hide API key toggle and separate **`SAVE`** / **`SAVE & SYNC`** actions.
- **High-Resolution, Click-to-Enlarge Help Screenshots:** Upgraded all embedded Help screenshots from 660px to crisp full-resolution **1280×764** PNGs, enlarged the Help window (`1060 × 720`), and added a full-window **Zoom Lightbox** with a **`100% ACTUAL SIZE` / `FIT TO WINDOW`** toggle on click.
- **APEX Hover Tooltips (`ApexTip.qml`):** Added concise dark APEX hover tooltips across KPI cards, analytical column headers on all 6 screens, and top-bar controls.

### Changed & Fixed
- **Top Bar Company Code Auto-Sync (`—` → `OPTC`):** Added live `backend.companyCode` binding and notified `settingsChanged()` on every FIO sync so the cyan company ticker displays immediately after setup/sync even when Company Code was left blank.
- **Outbound Cargo (`HAUL OUT`) Full `QtyStepper`:** Upgraded both the Outbound Cargo manual add bar and every cargo row on **`06. TRIP`** to support direct custom quantity entry plus **`-100 / -10 / -1 / +1 / +10 / +100`** steppers (matching Return Shopping).
- **Cleaner Top Navigation Bar:** Removed the redundant **`TOUR`** button from the top `SCRN:` bar (the guided tour remains accessible via **`Help → Interactive Guided Tour`** and inside the **`HELP`** window).

---

## [0.1.5] - 2026-12-22

### Fixed
- **Windows 11 Silent Startup Failure (`qt.conf` & QML Import Path):** Fixed a critical packaging bug in `prunops-windows-x64.zip` where MSYS2 Qt 6 placed QML modules in `qml/` without a `qt.conf` file, causing `prunops.exe` to exit silently on Windows machines without MSYS2 installed. Added `runtime/qt.conf` (`Plugins = plugins`, `QmlImports = qml`), explicit bundled QML import path registration in `src/main.cpp`, and an automated **Bare-Windows Isolated Smoke Test** in GitHub Actions (with MSYS2 stripped from `PATH`) to verify `prunops.exe` launches cleanly on every release.
- **Visible Windows Startup Diagnostics:** If QML initialization ever fails on Windows, PrUn Ops now writes `%LOCALAPPDATA%\prunops\startup-error.log` and shows a clear native Windows error dialog instead of exiting silently.

### Changed
- **Clean, Tidy Windows Portable Folder Layout:** Reorganized `prunops-windows-x64.zip` so the extracted root folder contains only **`prunops.exe`** (a tiny zero-dependency native Windows launcher with the PrUn Ops icon), **`README.md`**, **`CHANGELOG.md`**, **`LICENSE`**, and a single **`runtime/`** folder holding all Qt 6 DLLs, plugins, QML modules, `qt.conf`, and `prunops-app.exe`.
- **Embedded Windows App Icon (`share/prunops.ico`):** Embedded the multi-resolution PrUn Ops hexagon icon into both `prunops.exe` and `runtime/prunops-app.exe` for Windows Explorer and Taskbar.

---

## [0.1.4] - 2026-12-22

### Added
- **Active & Fulfilled In-Game Contracts in `03. EMPIRE` (`CONTR` / `CONTD`):**
  - Syncs live in-game contracts via FIO `GET /contract/allcontracts/{UserName}` (`cache/company_contracts.json`).
  - Active contracts (`CLOSED`, `PARTIALLY_FULFILLED`, `OPEN`) are pinned at the top of the **`Active`** goals tab with a distinct cyan left accent stripe, **`CONTR`** badge, full 7-char contract ID, due countdown, and condition progress bar.
  - Fulfilled contracts (`FULFILLED`) automatically move into the **`Completed`** tab while `CANCELLED` / `TERMINATED` / `BREACHED` contracts stay hidden.
- **Authentic In-Game `CONTD` Inspector Buffer & Cross-Page Deep-Links:**
  - Clicking any contract row (or **`CONTD ↗`**) opens a floating **`CONTD`** buffer displaying conditions in real Prosperous Universe phrasing (`Explore <planet>`, `Pick up N × MAT (X/N picked up)`, `Deliver`, `Provide/Pick up/Deliver shipment`, `Receive/Pay`, `Fulfill a faction contract`), ordered by `ConditionIndex` with **`Requires #N`** dependency pills and deadlines/durations.
  - Clickable cross-page jump pills inside **`CONTD`**, **`MAT`**, and **`PLI`** buffers: click a planet/address pill to jump directly to **`04. FINDER`** with that planet selected, click a material pill to jump straight to **`05. MARKET`** filtered to that commodity, or click action conditions to jump to **`01. OPS`** / **`02. PLAN`** / **`05. MARKET`**.
- **Universal Custom & Stepper Shopping Controls (`QtyStepper.qml`, `ShoppingQtyPopup.qml`):**
  - Everywhere you can add an item to the **`06. TRIP`** shopping list (`+` in `01. OPS` `XIT BURN`, `+ SHOP` in `02. PLAN` / `05. MARKET` / `CONTD`, `+14d` in `03. EMPIRE` `EMP IO`, `MAT` Inspector, and `06. TRIP`), you can now enter any custom amount or step with **`-100`**, **`-10`**, **`-1`**, **`+1`**, **`+10`**, and **`+100`** with live CX Ask cost, hold weight/volume, and current `In 06. TRIP` total preview.
  - Every row in **`06. TRIP`** Return Shopping List now supports inline **`-100 / -10 / -1`**, direct editable custom Qty input, and **`+1 / +10 / +100`**.

### Changed & Fixed
- **Preserved Completed Goals During `AUTO-ASSESS (≤10)`:** Green completed goals (`100% · Ready ✓`) are never automatically removed when running `AUTO-ASSESS (≤10)` — they remain visible until you explicitly click **`✓ ACK`** or **`×`** (only in-game contracts auto-archive to `Completed` once fulfilled in PrUn).
- **Focused `06. TRIP`-Only Tab Pulse:** Removed unfocused tab flashing from `02. PLAN` and `03. EMPIRE`; **`06. TRIP`** now pulses amber strictly when items are added to, removed from, or changed in quantity in **Outbound Haul** or **Return Shopping** while unfocused (never on sync, startup, or market price updates).

---

## [0.1.3] - 2026-12-22

### Added
- **Floating APEX Inspector Buffers (`InspectorWindow.qml`):** Click almost any asset or goal across the entire app to open a standalone, non-modal floating APEX buffer window with recursive drill-down and **`← BACK`** navigation history:
  - **`GOAL`** (click any Active or Completed goal row on `03. EMPIRE`): Full untruncated title, complete notes/rationale, live progress bar, ETA, live telemetry context, plus **`✓ ACK & ARCHIVE`**, **`EDIT GOAL`**, and **`DELETE`**.
  - **`MAT`** (click any square commodity chip anywhere in the app): Weight/volume, live CX Order Book (`Ask`/`Bid`/`Avg`/`Spread`/`Supply`/`Demand`/`Traded`), live Base Burn & Safe-Sell (`+ ADD 14d TO TRIP`), Holdings across bases/warehouses/ships, Produced By & Used In recipes (with clickable chips!), and quick **`+ BUY IN 06. TRIP`** / **`+ SELL IN HAUL OUT`** actions.
  - **`BLD`** (click any square building chip or building repair row): Plot area, industry expertise, workforce, Base CapEx, 180d Repair/day, live base count & condition, clickable construction/repair material chips, and production recipes.
  - **`SHP`** (click any ship row in `01. OPS` `FLEET` or `REPAIRS`): Location/ETA, `SF`/`FF` fuel, condition/age/due days, inline local nickname `SAVE`, live cargo hold chips (`t / m³`), and pending repair materials.
  - **`PLI`** (click planet subtitle link in `02. PLAN`, or double-click / **`OPEN BUFFER`** in `04. FINDER`): Jumps, surface, `NORMAL ENV`/`HARSH ENV`, COGC, fertility/G/T/P, clickable resource deposits & environmental mats, and **`+ CREATE BASE PLAN`**.
- **Automatic Live Expert Detection & Sync (`SimulationEngine::inferLiveExpertsForPlanet`):** Automatically infers active in-game Expert levels (`0`–`5`) directly from FIO `/production` `Efficiency` & `Condition` (zero extra API calls), auto-syncing **`02. PLAN`** experts alongside live recipes and resolving **`Expert`** goals automatically on **`03. EMPIRE`**.
- **Illustrated Built-In Help Manual (`HelpWindow.qml`):** Embedded crisp screen snippets across all 6 screens plus a dedicated **`BUFFERS`** help category covering clickable APEX Inspector buffers, live expert sync, and universal auto-updating goals.

### Changed & Fixed
- **Universal Auto-Updating & Auto-Resolving Advisor Goals (`advisor.cpp`, `backend.cpp`):**
  - Removed the hardcoded `checkKey` prefix allowlist in `recomputeGoals()` so **every current and future** advisor-generated goal automatically tracks live progress and flips to **`100% · Ready ✓`** on sync when resolved.
  - Added live fractional progress bars and refreshed telemetry labels on sync for fuel (`fuel:base`, `fuel:<reg>`), consumable buffers (`burn:*`, `burn:watch`), housing (`hab:*`), and low queues (`lowq:*`).
  - Auto-linked `settle:base2` (`Bases`) and added live FIO site detection for `tier:settlers` (resolves immediately when `HB2` or Settler buildings are built in-game).
  - Fixed edge cases where `burn:watch` or `lowq:*` could falsely resolve if stock dropped below 7 days or a line went idle; aligned advisor repair alerts to the `≤80%` threshold used in `01. OPS`.

---

## [0.1.2] - 2026-12-22

### Added
- **Floating Categorized `HELP` Window (`HelpWindow.qml`):** Replaced the small shortcuts popup with a standalone, resizable floating APEX documentation window accessible via the top-bar **`HELP`** button or the **`?`** shortcut. Includes **8 feature categories** (`00. START`, `01. OPS`, `02. PLAN`, `03. EMPIRE`, `04. FINDER`, `05. MARKET`, `06. TRIP`, and `KEYS & FAQ`), detailed instructions, formulas, pro tips, live full-text search across all topics, and a direct **`LAUNCH TOUR`** button.
- **Safe Save & Restore for `TOUR` on Synced Accounts:** Clicking **`TOUR`** after already syncing your live FIO account now persists your live data to disk, snapshots your full in-memory company state (including live FIO cache, galaxy index, active plan, haul/shopping lists, goals, metrics, and current screen tab), runs Demo Mode in a read-only sandbox, and automatically restores your exact live workspace with zero trace of test data as soon as you finish or close the tour.
- **Automated Regression Test (`tourSavesAndRestoresSyncedLiveState`):** Verifies end-to-end live state preservation and zero disk contamination when entering, mutating, and exiting Demo Mode from a synced account.
- **Release Changelog Automation:** GitHub Releases now automatically publish the corresponding version's changelog notes from `CHANGELOG.md` alongside `prunops-windows-x64.zip`, `SHA256SUMS.txt`, and GitHub Build Provenance attestation.

### Fixed
- **Input & Search Box Text Alignment (`ApexInput.qml`):** Switched `ApexInput` to inherit `QtQuick.Templates.TextField` directly with centered vertical alignment and an inline placeholder, eliminating Qt 6 Material's clipped floating placeholder label across all text and search fields.
- **Escape Shortcut Disambiguation:** Scoped `Escape` shortcuts between the main window and floating `HelpWindow` so pressing `Escape` cleanly closes whichever window or text focus is active without shortcut conflicts.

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
