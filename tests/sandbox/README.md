# Rumble Racing Sandbox & Trainer A/B Test Suite

Automated, tick-synchronized A/B test suite built on top of the Debug Sandbox Arena and In-Game Trainer Mod (`mods/debug_sandbox/`).

Runs identical scripted scenarios on **Original Retail (`work/SLUS_201.74.modded`)** and **Full-C Recompilation (`work/SLUS_201.74.full.modded`)**, compares EE RAM physics/HUD/VFX/actor telemetry and optional screenshots, and generates a structured Markdown + JSON diff report plus side-by-side PNG comparisons.

## Quick Commands

```powershell
# List all 54 registered tests across all 6 categories
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --list

# Run the ENTIRE 54-test A/B suite (Original vs Full-C) with screenshots
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --shots

# Run a single category A/B
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --category physics --shots
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --category stunts --shots
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --category powerups --shots
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --category props --shots
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --category ai --shots
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --category tracks_ui --shots

# Run specific tests A/B (with --show to watch PCSX2 live)
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --test physics_straight_accel,powerup_0_bad_gas_debuff,prop_golden_easter_eggs --shots --show

# Run on just one ELF (orig or full)
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --elf full --category powerups

# Re-inject debug_mod.c into both ELFs automatically before testing
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --reinject --category physics

# Offline re-compare two saved JSON runs (without launching PCSX2)
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --compare work/sandbox_runs/<run>/orig.json work/sandbox_runs/<run>/full.json
```

## Coverage (54 Tests / 6 Categories)

| Category | Module | Count | What It Covers |
| :--- | :--- | ---: | :--- |
| `physics` | `test_physics.py` | 9 | Straight acceleration/top speed, braking & reverse, left/right steering arcs, handbrake drift, perimeter `GrFi` wall collision, Rookie/Pro/Elite classes, car roster swap (IDs 0/12/24), Trainer Teleport Save/Warp, camera cycling |
| `stunts` | `test_ramps_stunts.py` | 10 | All 7 Sandbox Arena ramps (Warmup Kicker, Mega 3-segment Ramp, Corkscrew Barrel-Roll, Tabletop, West Spine, East Triple Whoops, North Half-Pipe), backflip + stunt boost, diagonal 360° roll (`00143150` regression), failed roof landing + auto-flip recovery |
| `powerups` | `test_powerups.py` | 16 | All 12 dedicated pickup cubes + 2s respawn, held-slot firing & shift, both held slots expiring on the same tick (`0017F790` `hud_slot` regression), all 12 power-ups individually (`0..11`: Bad Gas smoke/HUD expiry, Power Surge, Freeze ice cloud/HUD expiry, Bomb blast/proj, Joker roll, Twister launch, Nitro boost, Oil Slick barrel + slide/HUD expiry, Shield + Infinite toggle, Shockwave, Super Grip, Storm Cloud), 4-effect stacking & Clear All teardown |
| `props` | `test_props_hazards.py` | 8 | All 4 Zone B ground hazard mines (Bad Gas, Oil Slick, Freeze, Bomb) drive-over + 3s respawn, Zone C Golden Easter Eggs smash + 5s respawn, Zone D Stunt Time Bonuses, Zone E 8-prop destructible bowling alley, fresh arena actor inventory & visibility parity |
| `ai` | `test_ai_multi.py` | 5 | 4-car AI spline driving (`00177800`/`00179C70` dead-stop & respawn regression), car-to-car collision & Power Surge ramming, throwing Bad Gas & Freeze projectiles at AI, dropping Oil Slick barrel ahead of AI, 8-car full-grid stress test |
| `tracks_ui` | `test_tracks_ui.py` | 6 | Trainer Menu navigation + driving input suppression (throttle + stick held while the menu is open) + visual parity, proximity tooltip rendering, retail track loads (`DA1.TRK` Flip Out, `SE1.TRK` True Grits, `BL1.TRK` Bad Lands), Exit to 1P/2P Main Menu & `SELECT` re-entry to Sandbox |

## Outputs

Each run writes to `work/sandbox_runs/<timestamp>/` (or `--out <dir>`):
- `orig.json` / `full.json` — raw per-test telemetry metrics & timings
- `ab_report.md` / `ab_report.json` — pass/fail table with metric diffs & image MAD
- `orig/shots/`, `full/shots/`, and `ab_shots/<test>_ab.png` (side-by-side Original | Full-C) when `--shots` is enabled

## Result statuses & validity rules

| Status | Meaning |
| :--- | :--- |
| `PASS` | Original and Full-C metrics agree within tolerance **and** the original build reported the mechanic as fired |
| `FAIL` | A metric differs between the two builds |
| `INVALID` | Builds agree, but the **original** build did not trigger the mechanic under test (e.g. `hud_icon_active`, `blast_lifted_car`, `all_12_matched`, `faster_than_baseline`, `slowed_vs_normal` is `False`), so the agreement proves nothing. Treated as a failure (non-zero exit). Per-test overrides: `register_test(..., expect={"metric": value})` |
| `ERROR` | A build errored/timed out, or the test is missing from a `--compare` input |

Safety checks: `hold_for_ticks` raises `TimeoutError` (like `wait_ticks`) if the game stalls, so the runner restarts PCSX2; each session verifies the mod overlay inside the ELF matches `mods/debug_sandbox/build/debug_mod.elf` (stale injection -> clear error, re-run with `--reinject`); toolchain and ELF paths come from `config.toml`.

After editing `mods/debug_sandbox/debug_mod.c`, **always pass `--reinject`** (statics move, so harness addresses change).
