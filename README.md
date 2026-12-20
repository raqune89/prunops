# PrUn Ops (`prunops`)

A fast, standalone, cross-platform **Prosperous Universe** base planner and live operations center styled after the native **APEX** interface. Built with C++17 and Qt6 Quick (CMake) with zero OS-specific runtime dependencies—ready for Linux, macOS, and Windows.

## Features

- **`01. OPS` — Live Operations Dashboard:** Spendable cash, daily net profit, liquidation value, live FIO consumables burn & 14-day restock list, fleet fuel gauges (`SF`/`FF`) and jump counts, live production queues, and an interactive cargo haul & fuel % calculator.
- **`02. PLAN` — Full Base Simulator (PRUNplanner Replacement):** Multi-base planning with all 88 FIO buildings & 404 recipes, exact fertility / COGC / Experts (`0–5`) / workforce satisfaction & luxury toggles, planet environmental construction costs (`MCG`/`AEF`/`SEA`/`HSE`/`MGC`/`BL`/`INS`/`TSH`), 180-day repair degradation, planetary production fees, net Material I/O balance, net Shopping List (diffed against live base & owned inventory), and side-by-side Plan Comparison with marginal ROI payback.
- **`03. EMPIRE` — Empire Rollup, Roadmap & Daily Log:** Cross-base net material balance and profit rollup, auto-linked milestone/goal tracker with funding ETAs, and 1-click daily metrics snapshots.
- **`04. FINDER` — Galaxy Planet Finder:** On-demand compacted cache of all 4,576 planets + BFS star-system jump distance from any CX hub (`AI1`, `CI1`, `NC1`, `IC1`, `CI2`, `NC2`), filterable by resource deposit %, fertility, normal environment, and active COGC—with 1-click plan creation.
- **`05. MARKET` — Market & Recipe Explorer:** All 404 recipes ranked by live Profit/Area/Day at configurable efficiency, plus a full CX Market Browser across all 370 materials.

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| `1` – `5` | Switch APEX screens (`01. OPS` .. `05. MARKET`) |
| `R` | Sync live FIO telemetry & CX prices |
| `/` | Focus search in `04. FINDER` or `05. MARKET` |
| `N` | Create a new base plan |
| `,` | Open Settings (FIO username/API key, exchange, pricing, fuel) |
| `?` | Toggle keyboard shortcuts overlay |
| `Esc` | Close active dialog |
| `Q` / `Ctrl+Q` | Quit |

## Build, Test & Install

```bash
./bin/build
./bin/test -V
cmake --install build --prefix ~/.local
```

## Headless CLI Mode

```bash
prunops --status           # Print cached company KPIs
prunops --sim              # Print simulation summary for all saved plans
prunops --sim --json       # Machine-readable JSON output
```
