# Debug Sandbox Arena & In-Game Trainer Mod (`mods/debug_sandbox/`)

`mods/debug_sandbox/` is a standalone PlayStation 2 post-build overlay mod for *Rumble Racing* (`SLUS_201.74`) that turns the game into an instant-boot **3D Debug Sandbox Arena & In-Game Trainer** — without modifying a single game source file under `src/`.

It works identically on **both** the original retail `SLUS_201.74` and the full C recompilation `work/SLUS_201.74.full`, making it the foundation of the 54-test live PCSX2 A/B verification suite (`tests/sandbox/run_sandbox_tests.py`).

---

## 1. Architecture & Files

| File | Purpose |
|---|---|
| `mods/debug_sandbox/debug_mod.c` | Standalone C mod: direct-boot hook, in-game Trainer menu, custom Sandbox Arena geometry/actors/pickups, custom 3D Z-buffered world renderer, native game function calls. |
| `mods/debug_sandbox/sandbox_map.h` | Custom Sandbox Arena layout data (`GrIn` terrain, AI spline, 7 stunt ramps, Zone B–E props/hazards/pickups). |
| `mods/debug_sandbox/mod.ld` | GNU `ld` linker script placing the mod cleanly in isolated high EE RAM at `0x01F40000`. |
| `mods/debug_sandbox/inject_mod.py` | Compiles `debug_mod.c` with `ps2dev` GCC (with `ps2tr.gcc_stack` 16-byte stack alignment), injects the binary segment at `0x01F40000`, and patches 7 single-instruction `JAL` hooks. |

### Hook Sites (Automatically Trampoline-Aware)
`inject_mod.py` patches 7 `JAL` call sites and automatically follows entry jump trampolines (`j 0x002XXXXX`) when injecting into `work/SLUS_201.74.full`:

| Hook Function | Original Caller / Site | Role |
|---|---|---|
| `mod_boot_hook` | `0x00168090` (`0x001680B0`) | Skips Memory Card dialog & Frontend; boots straight into the Sandbox Arena. |
| `mod_frontend_screen100_hook` | `0x001898F0` (`0x00189D24`) | Allows returning to 1P/2P Frontend and re-entering Sandbox with `SELECT`. |
| `mod_race_update_hook` | `0x001670A0` (`0x001674E0`) | Per-frame Trainer menu logic, input handling, respawns, and arena state updates. |
| `mod_race_render_hook` | `0x001670A0` (`0x001674E8`) | Renders the Trainer overlay HUD and proximity tooltips. |
| `mod_sandbox_init_hook` | `0x001670A0` (`0x001671B0`) | Initializes custom Sandbox Arena `GrIn` terrain, AI spline, and prop/pickup actors. |
| `mod_sandbox_render_world_hook` | `0x00166480` (`0x00166828`) | Custom 3D Z-buffered renderer for Sandbox ramps, zones, and pickups. |
| `mod_pickup_collect_hook` | `0x00181390` (`0x00181488`) | Handles the 12 dedicated Power-Up pickup cubes (`0..11`) and respawn timers. |

---

## 2. Building & Injecting

```powershell
# Inject into the original retail ELF -> work/SLUS_201.74.modded
.venv/Scripts/python mods/debug_sandbox/inject_mod.py

# Inject into the compiled C ELF -> work/SLUS_201.74.full.modded
.venv/Scripts/python mods/debug_sandbox/inject_mod.py --input work/SLUS_201.74.full --output work/SLUS_201.74.full.modded
```

Boot either modded ELF in PCSX2 with `-elf`:
```powershell
pcsx2-qt -batch -elf work/SLUS_201.74.full.modded
```

> **Note:** After any edit to `debug_mod.c`, re-run `inject_mod.py` on both ELFs (or pass `--reinject` to `tests/sandbox/run_sandbox_tests.py`).

---

## 3. In-Game Controls & Trainer Features

- **Direct Boot:** Skips the Memory Card prompt and Frontend and drops you directly into the Sandbox Arena.
- **In-Game Trainer Controls:**
  - `SELECT` or `L1 + R1` — Toggle the Trainer Menu (driving inputs are suppressed while open)
  - `D-Pad Up / Down` — Select menu item
  - `D-Pad Left / Right` — Change value (Car ID `0..35`, Class `Rookie/Pro/Elite`, Track, Car count `1..8`, Power-Up `0..11`)
  - `Cross (X)` — Execute / Swap Car or Track / Fire Power-Up / Teleport
  - `Square` — Apply selected Power-Up as Self Buff/Debuff (with HUD timer)
  - `Triangle` — Grant selected Power-Up to HUD Slot (or Save Teleport Spot)

---

## 4. Sandbox Arena Layout & Automated A/B Testing

The custom Sandbox Arena is organized into deterministic test zones used by the **54-test A/B suite** (`tests/sandbox/README.md`):
- **7 Stunt Ramps:** Warmup Kicker, Mega 3-segment Ramp, Corkscrew Barrel-Roll, Tabletop, West Spine, East Triple Whoops, North Half-Pipe.
- **12 Dedicated Power-Up Cubes (`0..11`):** Bad Gas, Power Surge, Freeze, Bomb, Joker, Twister, Nitro, Oil Slick, Shield, Shockwave, Super Grip, Storm Cloud (with 2s respawn).
- **Zone B–E Props & Hazards:** 4 drive-over ground hazard mines (3s respawn), Golden Easter Eggs (5s respawn), Stunt Time Bonuses, and an 8-prop destructible bowling alley.
- **AI Spline & Multi-Car Grid:** Supports 1–8 cars for AI spline driving, car-to-car collisions, and projectile/barrel testing.

Run the automated A/B suite comparing `SLUS_201.74.modded` vs `SLUS_201.74.full.modded`:
```powershell
.venv/Scripts/python tests/sandbox/run_sandbox_tests.py --reinject --shots
```
See [docs/tools/test-suites.md](test-suites.md) and `tests/sandbox/README.md` for all 54 tests and report formats.
