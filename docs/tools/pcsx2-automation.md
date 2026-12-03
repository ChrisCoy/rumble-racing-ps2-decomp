# Live PCSX2 Automation & Boot Debugging (`campaign.py`, `drive.py`, `boot_check.py`, `bisect_boot.py`)

All four tools in this group talk to **PCSX2-MCP's DebugServer** (TCP JSON-RPC on `127.0.0.1:21512`, configured in `config.toml [pcsx2]`). Use them only when offline tools (`difftest.py`, `tests/run_tests.py`) cannot answer the question — i.e., when capturing new gameplay samples or debugging live emulator boot/gameplay behavior.

---

## 1. `tools/drive.py` — Headless Controller Driver

PCSX2's DebugServer does not inject DualShock2 pad events directly, so `drive.py` patches `scePadRead` (`0x0010EBF0`) in live EE RAM with a 10-instruction stub that copies 32 pad bytes from a mailbox at `0x000F0000`. Writing to `0x000F0000` presses any combination of buttons or analog sticks deterministically.

```powershell
# Launch PCSX2 headless and patch scePadRead (keep running in background)
.venv/Scripts/python tools/drive.py launch

# Send controller inputs
.venv/Scripts/python tools/drive.py press CROSS --hold 0.3 --times 2 --gap 0.5
.venv/Scripts/python tools/drive.py hold CROSS,RIGHT
.venv/Scripts/python tools/drive.py stick --lx 255
.venv/Scripts/python tools/drive.py release

# Capture only the PCSX2 window to a PNG
.venv/Scripts/python tools/drive.py shot work/screen.png

# Terminate PCSX2 cleanly
.venv/Scripts/python tools/drive.py kill
```

---

## 2. `tools/campaign.py` — Automated Difftest Sample Capture

Boots the **original retail game** headless in PCSX2, navigates the menus into a race (using `tools/drive.py`), and drives with scripted/random inputs (never pressing `START`/`SELECT`) while rotating EE breakpoints over every function that still lacks samples. On each breakpoint hit, it runs the original function in `ps2tr/r5900.py` against live RAM, saving only the touched 4 KB pages into `work/difftest/<ADDR>/sNNN.json` + `.npz`.

```powershell
# Capture samples on Track 0 for 5 minutes
.venv/Scripts/python tools/campaign.py --track 0 --minutes 5

# Custom race configuration (car, class, difficulty, mirror view, no power-ups)
.venv/Scripts/python tools/campaign.py --track 3 --car 2 --car-class 1 --difficulty 2 --powerups-off --mirror --minutes 10
```
- **Logs & outputs:** `work/campaign.log`, `work/campaign_*.png`, `work/difftest/<ADDR>/sNNN.{json,npz}`.
- **Note:** Functions whose execution exceeds the capture budget (e.g. infinite main loops) are automatically recorded in `work/difftest/_skip.json`.

---

## 3. `tools/boot_check.py` — Headless Boot Health Checker

Boots any ELF in PCSX2 (with the retail disc mounted for `cdrom0:` IOP modules and assets), periodically samples the EE PC and stack to print a symbolized backtrace, and optionally saves a screenshot (`--shot`).

```powershell
# Check if the compiled C ELF boots to the title/memory-card VSync loop
.venv/Scripts/python tools/boot_check.py work/SLUS_201.74.full --seconds 30 --linked work/obj/_linked.elf --shot work/boot.png

# Show the PCSX2 window instead of running hidden
.venv/Scripts/python tools/boot_check.py work/SLUS_201.74.full --seconds 30 --show
```
- **Interpreting output:** On *Rumble Racing*, a healthy boot parks in `VSync` (`0x00109820`) called from `sceGsSyncV` at the memory-card prompt. Hanging in `VSync2`, hitting an exception vector (`0x80000180`), or a black frame (`lit=0.0`) indicates a boot regression.

---

## 4. `tools/bisect_boot.py` — Delta-Debugging Boot Bisector

When a batch of C functions breaks boot in PCSX2, `bisect_boot.py` performs delta debugging: it builds `base + subset` via `tools/build_full_elf.py --only-file`, runs `boot_check.py` as the oracle, keeps passing halves in the known-good set, and isolates the exact culprit function(s).

```powershell
# Bisect a specific pool of candidate functions against a known-good base
.venv/Scripts/python tools/bisect_boot.py --pool 00100A18,00109860,0012B190 --base-all

# Verify each pool function individually against the base
.venv/Scripts/python tools/bisect_boot.py --pool 00100A18,00109860 --base-all --verify
```
- **Log:** Appended to `work/bisect_boot.log`.
- **LLM tip:** Before running `bisect_boot.py` (which launches PCSX2 repeatedly), try `tools/difftest.py tree <CALLER> --bisect` first — it is 100% offline and ~50× faster!
