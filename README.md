# PrUn Ops (`prunops`)

A fast, standalone, cross-platform **Prosperous Universe** base planner, round-trip shopping calculator, and live operations center styled after the native **APEX** interface.

Built with **C++17** and **Qt6 Quick** (CMake) with zero OS-specific runtime dependencies—runs natively on Linux, macOS, and Windows. All data is synced read-only from the community **FIO** API and stored locally on your machine.

---

## Features

| Screen | Key | What it does |
| :--- | :---: | :--- |
| **`01. OPS`** | `1` | **Live Operations & Repairs:** Spendable cash, daily profit, liquidation value, **Live Burn + Queued Order Inputs + Safe-to-Sell** (`XIT BURN`), Fleet fuel gauges & custom ship names (`FLT`), **Production Lines** (`PROD`) & automated **Building/Ship Repair Tracker** (`REPAIRS` with `≤80%` due alerts & repair mats), Quick Haul (`PACK SURPLUS`), and live **Storage Inventories** (`INV`). |
| **`02. PLAN`** | `2` | **Full Base Simulator (PRUNplanner Replacement):** All 88 FIO buildings & 404 recipes, exact fertility / CoGC / Experts (`0–5`) / workforce satisfaction & luxury toggles, planet environmental construction costs (`MCG`/`AEF`/`SEA`/`HSE`/`MGC`/`BL`/`INS`/`TSH`), 180-day repair degradation, planetary production fees, **Auto-Sync Live Recipes** from FIO `/production`, plan renaming, Material I/O, Construction Shopping List (diffed against live base & inventory), and side-by-side Plan Comparison with marginal ROI payback. |
| **`03. EMPIRE`** | `3` | **Empire Rollup, Goals & Growth Log:** Cross-base net material balance (`EMP IO`), on-demand **Game-State Goal Advisor** (`AUTO-ASSESS (≤10)` & `SUGGEST`) with live progress tracking and an acknowledge-to-**`Completed`** archive, plus a timestamped Daily Metrics & Net Worth Growth Log (`LOG`). |
| **`04. FINDER`** | `4` | **Galaxy Planet Finder:** On-demand compacted index of all 4,576 planets + BFS star-system jump distance from any CX hub (`AI1`, `CI1`, `NC1`, `IC1`, `CI2`, `NC2`), filterable by resource concentration, fertility, normal environment, and active CoGC—with 1-click plan creation. |
| **`05. MARKET`** | `5` | **Market & Recipe Explorer:** All 404 recipes ranked by live Net Profit/Area/Day at configurable efficiency & workforce tier, plus a full CX Market Browser across all 370 materials with bid/ask spread, supply, and demand. |
| **`06. TRIP`** | `6` | **Round-Trip Haul & Shopping Planner:** Balances **Outbound Sales (`HAUL OUT`)** and **Return Shopping (`SHOP IN`)** together—computes live `Buying Power at CX` (`Cash + Outbound Sales`), dual ship hold (`t`/`m³`) & cash bars, round-trip fuel efficiency verdict (`WORTH IT` / `OK TRIP` / `OVER BUDGET` / `OVER HOLD`), 1-click **`+ BURN RESTOCK` / `+ PLAN BUILD` / `+ BASE FUEL` / `+ REPAIRS`**, and **`FIT BUDGET & HOLD`** priority scaling. |

**Quality-of-life extras:**
- **Add to Shopping List from anywhere:** `+` / `+ SHOP` / `+14d` / `+10` buttons across `01. OPS`, `02. PLAN`, `03. EMPIRE`, and `05. MARKET` feed straight into `06. TRIP`.
- **Clickable column sorting** across all analytical tables (`▲` / `▼`).
- **Keyboard-first navigation:** Clicking outside any search/text box or pressing `Esc` immediately releases focus so `1`–`6` and single-key shortcuts always work.
- **Headless CLI mode** (`--status`, `--sim`, `--advise`, `--assess`, `--json`) for scripting and terminal checks.

---

## Installation

### Windows (Easiest — Portable `.zip`)
1. Go to the **[Releases](https://github.com/raqune89/prunops/releases)** page and download **`prunops-windows-x64.zip`**.
2. Right-click the `.zip` → **Extract All...** to any folder (e.g., `C:\Apps\prunops\`).
3. Open the extracted folder and double-click **`prunops.exe`**.
   - *(Note: Because the open-source binary isn't code-signed, Windows SmartScreen may show a warning on first launch—click **More info → Run anyway**.)*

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

### Linux & macOS Prerequisites
- C++17 compiler (`g++` or `clang++` or MSVC)
- `cmake` (`≥ 3.21`)
- **Qt 6** (`qt6-base`, `qt6-declarative`, `qt6-svg`)

#### Arch Linux / Omarchy
```bash
sudo pacman -S --needed base-devel cmake qt6-base qt6-declarative qt6-svg
```

#### Ubuntu / Debian
```bash
sudo apt install build-essential cmake qt6-base-dev qt6-declarative-dev libqt6svg6-dev qml6-module-qtquick-controls qml6-module-qtquick-layouts
```

#### Fedora
```bash
sudo dnf install gcc-c++ cmake qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtsvg-devel
```

#### macOS (Homebrew)
```bash
brew install cmake qt@6
export CMAKE_PREFIX_PATH="$(brew --prefix qt@6)"
```

### Build, Test & Install
```bash
git clone https://github.com/raqune89/prunops.git
cd prunops

./bin/build
./bin/test -V
cmake --install build --prefix ~/.local
```

Run `prunops` from your terminal or launch **PrUn Ops** from your desktop app launcher.

---

## Logging In (Connecting FIO)

**PrUn Ops** uses the community **[FIO](https://fio.fnar.net/)** API (**read-only**—it never asks for your Prosperous Universe password and never executes in-game actions).

1. **Set up FIO in Prosperous Universe** (if you haven't already):
   - Install the **FIO** browser extension (or Refined PrUn with FIO enabled) and log into APEX so FIO receives your live company data.
   - Generate a **Read-Only API Key** in your FIO account settings (under **API Keys** → create a key with **Allow Writes** unchecked).
2. **Configure PrUn Ops:**
   - Launch `prunops` and click **`SET`** in the top-right bar (or press **`,`**).
   - Enter your **FIO Username** and **FIO Read-Only API Key**.
   - Confirm your **Exchange** (`AI1`, `CI1`, `NC1`, `IC1`, `CI2`, or `NC2`), **Ship Weight/Volume Cap** (default `500t / 500m³`), and **Round-Trip Fuel** (`SF` / `FF` for your home planet ↔ CX route).
   - Click **`SAVE`**.
3. **Sync your empire:**
   - Click **`SYNC`** (or press **`R`**) to pull live balances, inventories, burn rates, ships, production queues, building/ship conditions, and live CX prices.
   - Open **`02. PLAN`** (`2`) and click **`SYNC BASES`** to automatically import all of your live planets, buildings, and active recipes.
   - *(Optional)* Open **`04. FINDER`** (`4`) and click **`DOWNLOAD GALAXY INDEX`** once (~2 MB cached locally) to enable instant scouting across all 4,576 planets.

> **Tip:** On first launch, if you already keep a `.env` file with `FIO_USERNAME` and `FIO_API_KEY`, credentials are stored locally in `~/.local/share/prunops/settings.json` (or your platform's Qt `AppLocalDataLocation`)—never inside the repository.

---

## How to Use PrUn Ops

### Recommended Daily Workflow
1. **Press `R` to Sync (`01. OPS`):**
   - Check **`XIT BURN`** for any red **`SHORT Q!`** / **`RESTOCK!`** or yellow **`WATCH`** items (shows both workforce burn and live queued production inputs).
   - Click the **`REPAIRS`** tab next to `PRODUCTION LINES` to see if any building or ship has dropped to **`≤ 80%`** condition (wait until ~75–80% before repairing to avoid rounding waste!).
   - Click **`PACK SURPLUS`** to load every safe-to-sell local surplus into your outbound haul (automatically holds back `7d` local workforce reserve + `max(Queued, 1d)` local production inputs, and never packs fuel or prefabs).
2. **Plan Your Round Trip (`06. TRIP`, key `6`):**
   - Click **`+ BURN RESTOCK`**, **`+ BASE FUEL`**, **`+ REPAIRS`**, or **`+ PLAN BUILD`** (or send specific items via **`+`** / **`+ SHOP`** buttons from any other tab).
   - Watch **`TRIP VERDICT`** in the top-left: wait until fuel overhead drops to **`≤ 10%`** (**`WORTH IT`** green) or **`≤ 20%`** (**`OK TRIP`** yellow) before flying.
   - If you go **`OVER BUDGET`** or **`OVER HOLD`**, click **`FIT BUDGET & HOLD`** to scale your shopping list cleanly by priority (`FUEL → BURN → REPAIR → BUILD / MANUAL`).
3. **Model Expansions (`02. PLAN`, key `2`):**
   - Keep **`Auto-sync`** checked on your active base so `Active Recipe Mix` always mirrors your live FIO queues.
   - Click **`CLONE`**, rename your copy (e.g. `"Wave 2"`), add buildings, and check **`Shopping List`** (`Diff vs Live Base` + `Subtract Owned Inventory`) and **`Compare Plans`** for exact marginal ROI payback.
   - Click **`+ SEND ALL TO 06. TRIP`** when you're ready to buy the prefabs.
4. **Track Progress (`03. EMPIRE`, key `3`):**
   - Click **`AUTO-ASSESS (≤10)`** whenever you want the advisor to inspect your live game state and generate prioritized operational & expansion goals.
   - Click **`✓ ACK`** on completed goals to archive them in **`Completed`**.
   - Click **`+ LOG SNAPSHOT`** after major builds or hauls to track your real Cash, Liquidation Value, and Net Worth Δ over time.

---

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| `1` – `6` | Switch APEX screens (`01. OPS` .. `06. TRIP`) |
| `R` | Sync live FIO telemetry & CX prices |
| `/` | Focus search (`04. FINDER`, `05. MARKET`, or `06. TRIP`) |
| `N` | Create a new base plan |
| `A` | Open Game-State Goal Advisor (`SUGGEST`) |
| `,` | Open Settings |
| `?` | Toggle keyboard shortcuts overlay |
| `Esc` | Close active dialog or unfocus active text/search box |
| `Q` / `Ctrl+Q` | Quit |

---

## Headless CLI Mode

`prunops` can also run without a GUI (great for terminal checks or scripts):

```bash
prunops --status           # Print cached company KPIs
prunops --sim              # Print simulation summary for all saved plans
prunops --advise           # Print live game-state goal recommendations
prunops --assess           # Generate up to 10 goals from live state
prunops --sim --json       # Machine-readable JSON output
```

---

## Local Data Storage

All user files are stored locally under:
- **Windows:** `%LOCALAPPDATA%\prunops\`
- **Linux:** `~/.local/share/prunops/`
- **macOS:** `~/Library/Application Support/prunops/`

Stored files (never committed to git):
- `settings.json` — FIO credentials, exchange, ship capacities, fuel burn, and custom ship aliases
- `plans.json` — saved base plans and recipe mixes
- `goals.json` — active & archived goals
- `metrics.json` — daily net worth & growth snapshots
- `haul.json` & `shopping.json` — `06. TRIP` outbound cargo and return shopping list
- `cache/` — cached FIO JSON/CSV responses and the compacted 4,576-planet galaxy index

## License

MIT — see [LICENSE](LICENSE).
