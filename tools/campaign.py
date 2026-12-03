"""Record difftest samples for ALL functions while the original game races with random controller input.

    python campaign.py --track 0 --minutes 5      # track = number of RIGHT presses on the track-select screen

Boots the original game headless (scePadRead patched, see drive.py), navigates the menus into a single race,
then drives randomly (never START/SELECT, so the race is never paused/quit) while rotating breakpoints over every
function that still lacks samples. Each hit runs the original function in the interpreter against live memory
and saves the touched pages (difftest.capture). Progress: work/campaign.log, screenshots work/campaign_*.png.
"""
from __future__ import annotations

import argparse
import json
import os
import random
import subprocess
import threading
import time
import traceback
from collections import deque
from pathlib import Path
import sys

_REPO_ROOT = Path(__file__).resolve().parent.parent
if str(_REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT))

from tools import difftest, drive
from ps2tr import ROOT, binary, names

LOG = ROOT / "work" / "campaign.log"
SKIP_FILE = ROOT / "work" / "difftest" / "_skip.json"  # functions whose capture blew the budget (never return)


def log(msg: str):
    line = time.strftime("%H:%M:%S ") + msg
    print(line, flush=True)
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(line + "\n")


def counts() -> dict[int, int]:
    out = {}
    for a, p in names.all_source_paths():
        key = f"{a:08X}"
        if p.exists():
            out[a] = len(list((difftest.DT / key).glob("s*.json")))
    return out


def press(c, buttons, hold=0.3, after=1.0):
    c.write(drive.MAILBOX, drive.pad_bytes(set(buttons))); time.sleep(hold)
    c.write(drive.MAILBOX, drive.pad_bytes(set())); time.sleep(after)


NAV_REF = ROOT / "work" / "nav_ref"
_refs = {}


def _norm(p):
    """Game picture only, resized to 320x224. The 4:3 picture is centred between black side bars: its columns are
    found from the lit-pixel profile, its bottom from the window border line, its height = width*3/4
    (dark bottom rows of some screens would otherwise shrink a lit-row bounding box)."""
    from PIL import Image
    a = Image.open(p).convert("RGB")
    mask = a.convert("L").point(lambda v: 255 if v > 12 else 0)
    body = mask.crop((0, 20, a.size[0], a.size[1]))
    bar = body.resize((body.size[0], 1), Image.BOX)
    cols = list(getattr(bar, "get_flattened_data", bar.getdata)())   # fraction of lit pixels per column
    def longest(vals):  # longest run of lit lines (ignores 1-px window borders)
        best, start = (0, 0, 0), None
        for i, v in enumerate(list(vals) + [0]):
            if v > 25 and start is None:
                start = i
            elif v <= 25 and start is not None:
                best = max(best, (i - start, start, i)); start = None
        return best
    w, x0, x1 = longest(cols)
    if w < a.size[0] * 0.3:
        x0, x1 = round(a.size[0] * 344 / 1940), round(a.size[0] * 1596 / 1940)   # (nearly) black frame: 1940x978 layout, scaled
    # The picture fills the client height and ends on the window's 1-px grey bottom border (a few px above the image
    # bottom at any Windows scaling): anchor there and go up width*3/4. Content-independent (dark menu tops broke
    # a lit-row search).
    gray = a.convert("L")
    bottom = next((y for y in range(a.size[1] - 2, a.size[1] - 40, -1)
                   if 25 <= gray.getpixel(((x0 + x1) // 2, y)) <= 60 and gray.getpixel(((x0 + x1) // 2, y + 1)) <= 12),
                  a.size[1] - 8)
    h = round((x1 - x0) * 3 / 4)
    top = max(0, bottom - h)
    return a.crop((x0, top, x1, top + h)).resize((320, 224))


def _d(a, b):
    from PIL import ImageChops, ImageStat
    return sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 3


def _sig(im) -> frozenset:
    """Yellow help-bar text along the bottom of the menus ("Advance", "Change Selection", ...): differs per menu
    and is drawn over a dark band, unlike the animated video backgrounds that make whole-frame diffs useless."""
    px = im.load(); s = set()
    for y in range(188, 218):
        for x in range(0, 320):
            r, g, b = px[x, y]
            if r > 170 and g > 150 and b < 120:
                s.add((x, y))
    return frozenset(s)


def _sigd(x, y) -> float:
    return 1 - len(x & y) / max(len(x | y), 1)


def _sigd_loose(x, y) -> float:
    """1 - overlap of two help-bar signatures under the best horizontal shift (the track-select bar is a marquee):
    fraction of the smaller set's pixels within 1 px of the other set, also penalising very different sizes."""
    if not x or not y:
        return 1.0
    if len(x) > len(y):
        x, y = y, x
    near = {(px + ax, py + ay) for px, py in y for ax in (-1, 0, 1) for ay in (-1, 0, 1)}
    best = 0
    for dx in range(-160, 161):
        best = max(best, sum((px + dx, py) in near for px, py in x))
    return 1 - best / len(x) * min(1.0, 1.5 * len(x) / len(y))


_TL_BOX = (20, 15, 100, 85)


def screen_state() -> tuple[str, float]:
    """Classify the current PCSX2 frame against reference captures (work/nav_ref/<state>[_N].png) by the
    help-bar signature; 'intro' (no help bar) by whole-frame distance. Returns (state, distance 0..100)."""
    if not _refs:
        for p in NAV_REF.glob("*.png"):
            im = _norm(p)
            _refs[p.stem] = (p.stem.split("_")[0], im, _sig(im))
    tmp = ROOT / "work" / "_nav.png"
    drive.shot(str(tmp))
    im = _norm(tmp); sig = _sig(im)
    # car / track select: static top-left panel (Rookie/Pro/Elite box resp. track art); both help bars are marquees
    tl = im.crop(_TL_BOX).convert("L")
    st = min((_d(tl, r[1].crop(_TL_BOX).convert("L")), r[0]) for r in _refs.values() if r[0] in ("car", "track"))
    if st[0] < 3:
        return st[1], st[0]
    if len(sig) >= 30:
        refs = [r for r in _refs.values() if len(r[2]) >= 30]
        best = min((_sigd(sig, r[2]) * 100, r[0]) for r in refs)
        if best[0] < 50:
            return best[1], best[0]
        # marquee help bar (track select) or shifted text: shift-tolerant match, accepted only if unambiguous
        loose = sorted((_sigd_loose(sig, r[2]) * 100, r[0]) for r in refs)
        others = [d for d, n in loose if n != loose[0][1]]
        if loose[0][0] < 5 and (not others or others[0] >= loose[0][0] + 10):
            return loose[0][1], loose[0][0]
        return "unknown", best[0]
    best = min((_d(im, r[1]), r[0]) for r in _refs.values() if r[0] == "intro")
    return (best[1] if best[0] < 30 else "unknown"), best[0]


# "Unlock everything" password (unlocks all tracks + cars; without it only tracks 0-2 are selectable).
UNLOCK_PASSWORD = "apmsswdro"
PW_GRID = "abcdefghijklmnopqrstuvwxyz0123456789"   # 9 columns x 4 rows; row 4 = Space(0-2) Back(3-5) End(6-8)


def apply_password(c, text: str = UNLOCK_PASSWORD):
    """From a freshly booted main menu (cursor on '1 Player'): Game Options -> Load and Save -> RIGHT (Password)
    -> X, type `text` on the letter grid, End, confirm Yes, back out. Leaves the cursor on '1 Player'."""
    log(f"nav: entering password {text}")
    for _ in range(5):
        press(c, ["DOWN"], hold=0.1, after=0.5)        # main: 1 Player -> Game Options
    press(c, ["CROSS"], after=2)
    for _ in range(2):
        press(c, ["DOWN"], hold=0.1, after=0.5)        # Audio Options -> Load and Save
    press(c, ["RIGHT"], hold=0.1, after=0.8)           # Memory Card -> Password
    press(c, ["CROSS"], after=2)
    r = col = 0
    for ch in text.lower():
        tr, tc = divmod(PW_GRID.index(ch), 9)
        for key, n in (("DOWN", tr - r), ("UP", r - tr), ("RIGHT", tc - col), ("LEFT", col - tc)):
            for _ in range(max(0, n)):
                press(c, [key], hold=0.1, after=0.4)
        r, col = tr, tc
        press(c, ["CROSS"], hold=0.1, after=0.6)
    for _ in range(4 - r):
        press(c, ["DOWN"], hold=0.1, after=0.4)        # bottom row keeps the column: 3-5 = Back, 6-8 = End
    for _ in range(2 - col // 3):
        press(c, ["RIGHT"], hold=0.1, after=0.4)        # each RIGHT moves one button: Space -> Back -> End
    press(c, ["CROSS"], after=2)                        # End -> "Password will update current data?"
    press(c, ["LEFT"], hold=0.1, after=0.6)             # No -> Yes
    press(c, ["CROSS"], after=2.5)
    press(c, ["TRIANGLE"], after=2)                     # Game Options -> main (cursor still on Game Options)
    for _ in range(5):
        press(c, ["UP"], hold=0.1, after=0.5)


def apply_main_options(c, difficulty: int = 0, powerups_off: bool = False, mirror: bool = False):
    """Main menu, cursor on '1 Player': Difficulty RIGHT x difficulty (0 Forgiving, 1 Intense, 2 No Mercy),
    Power-Ups RIGHT once = Off, Game Options -> Rear-View RIGHT = Mirror (default Look-Back). Leaves the cursor on
    '1 Player'. Screens: work/opts/montage.png."""
    log(f"nav: main options difficulty={difficulty} powerups_off={powerups_off} mirror={mirror}")
    for _ in range(2):
        press(c, ["DOWN"], hold=0.1, after=0.6)        # -> Difficulty
    for _ in range(difficulty):
        press(c, ["RIGHT"], hold=0.1, after=0.8)
    press(c, ["DOWN"], hold=0.1, after=0.6)            # -> Power-Ups
    if powerups_off:
        press(c, ["RIGHT"], hold=0.1, after=0.8)
    up = 3
    if mirror:
        for _ in range(2):
            press(c, ["DOWN"], hold=0.1, after=0.6)    # -> Game Options
        press(c, ["CROSS"], after=2.5)
        for _ in range(4):
            press(c, ["DOWN"], hold=0.1, after=0.6)    # Audio Options -> Rear-View
        press(c, ["RIGHT"], hold=0.1, after=0.8)       # Look-Back -> Mirror
        press(c, ["TRIANGLE"], after=2.5)              # back to main, cursor on Game Options
        up = 5
    for _ in range(up):
        press(c, ["UP"], hold=0.1, after=0.6)


def navigate(c, track: int, timeout=240, mode: int = 0, car: int = 0, password: bool = True, cup: int = 0,
             car_class: int = 0, difficulty: int = 0, powerups_off: bool = False, mirror: bool = False) -> bool:
    """Menu state machine driven by screenshots. Returns True once the race HUD is visible.
    mode = DOWN presses on the race-selection menu (0 Single Race, 1 Championship, 2 Stunt Challenge, 3 Showdown);
    car = RIGHT presses on the car-selection screen; track = RIGHT presses on the track-selection screen
    (only tracks 0-2 are unlocked without a save; password=True enters the unlock-all code first).
    cup = RIGHT presses on the Championship cup screen (mode 1; comes right after the car screen; 13 cups:
    0 Rookie 1, 1 Rookie 2, 2 EA Rookie, 3-5 Pro 1-3, 6 EA Pro, 7-10 Elite 1-4, 11 EA Elite, 12 EA Stunt)."""
    pw_done = not password
    t0 = time.time(); seen_main = False; track_done = False; last = None
    mode_done = mode == 0; car_done = car == 0 and car_class == 0; track_go = None; unk_since = None; adv = 0
    car_seen = False; cup_done = cup == 0
    opts_done = not (difficulty or powerups_off or mirror)
    while time.time() - t0 < timeout:
        service_hook(c)
        state, dist = screen_state()
        if state != last:
            log(f"nav: {state} ({dist:.1f})"); last = state
        if state == "race":
            return True
        unk_since = (unk_since or time.time()) if state == "unknown" else None
        if state == "memcard":
            press(c, ["CROSS"], after=2)
        elif state == "intro" or (state == "unknown" and not seen_main and time.time() - t0 > 25):
            press(c, ["START"], after=2)
        elif state == "racesel" and not mode_done:
            seen_main = True
            for _ in range(mode):
                press(c, ["DOWN"], hold=0.1, after=0.8)
            mode_done = True
            press(c, ["CROSS"], after=2)
        elif state == "unknown" and car_seen and not cup_done and mode == 1:
            time.sleep(2.0)   # cup screen (help bar is a marquee: not matched); cursor on Rookie Cup 1
            for _ in range(cup):
                press(c, ["RIGHT"], hold=0.1, after=1.0)
            cup_done = True; unk_since = time.time() - 8   # next pass: advance with CROSS
            time.sleep(1.0)
        elif state == "car" and not car_done:
            for _ in range(car_class):   # car class: DOWN = Rookie -> Pro -> Elite
                press(c, ["DOWN"], hold=0.1, after=1.5)
            for _ in range(car):
                press(c, ["RIGHT"], hold=0.1, after=1.0)
            car_done = True
            time.sleep(1.0)
        elif state == "main" and not pw_done:
            seen_main = True
            apply_password(c)
            pw_done = True
        elif state == "main" and not opts_done:
            seen_main = True
            time.sleep(1.0)
            apply_main_options(c, difficulty, powerups_off, mirror)
            opts_done = True
        elif state in ("main", "racesel", "car"):
            seen_main = True
            car_seen = car_seen or state == "car"
            press(c, ["CROSS"], after=2)
        elif state == "track":
            seen_main = True
            if not track_done:
                for _ in range(track):
                    press(c, ["RIGHT"], hold=0.1, after=1.0)
                track_done = True
                time.sleep(1.0)
                continue
            press(c, ["CROSS"], after=3)
            track_go = time.time()
        elif state == "unknown" and track_go and time.time() - track_go > 18:
            return True  # left track select long enough ago and no menu matches: loading done -> race
        elif state == "unknown" and seen_main and not track_go and unk_since and time.time() - unk_since > 8 and adv < 3:
            press(c, ["CROSS"], after=2)   # extra screen of some modes (e.g. Championship): advance
            adv += 1; unk_since = time.time()
        elif state == "unknown" and seen_main and adv >= 3 and unk_since and time.time() - unk_since > 20:
            return True  # no track select in this mode; nothing menu-like for 20 s -> racing
        else:
            time.sleep(1.5)
    return False


def reach_main_menu(c, timeout=120) -> bool:
    """Click through intro/memory-card dialogs (the attract demo only starts from the main menu)."""
    t0 = time.time(); last = None
    while time.time() - t0 < timeout:
        state, dist = screen_state()
        if state != last:
            log(f"nav: {state} ({dist:.1f})"); last = state
        if state == "main":
            return True
        if state == "memcard":
            press(c, ["CROSS"], after=2)
        elif state == "intro" or (state == "unknown" and time.time() - t0 > 25):
            press(c, ["START"], after=2)
        else:
            time.sleep(1.5)
    return False


RACE_EXTRA: dict[str, float] = {}   # --race-extra: more buttons (START = pause menu FUN_001b3cd0, SELECT, d-pad)


def random_input(rng: random.Random) -> bytes:
    btn = set()
    for b, prob in RACE_EXTRA.items():
        if rng.random() < prob:
            btn.add(b)
    if rng.random() < 0.85:
        btn.add("CROSS")                      # accelerate
    if rng.random() < 0.10:
        btn.add("SQUARE")
    for b in ("CIRCLE", "TRIANGLE", "L1", "R1", "R2", "L2"):
        if rng.random() < 0.06:
            btn.add(b)
    lx = int(max(0, min(255, rng.gauss(128, 70))))
    return drive.pad_bytes(btn, lx=lx)


# attract-demo setup (func_001877D0 with param_1 != 0, found in the translation):
#   D_00228722 = 1 (demo flag), track = GP16(0x1306) = D_002288B0 (rand&7), reverse = D_002288B1,
#   racer table at gp+0xA80: [0]=count, entry i at +i*8, car id in byte +2. Single exit (jr ra) below.
GP = 0x001F16F0
DEMO_SETUP_RET = 0x00188E28   # just before track/reverse -> gp+0x1306 + track file names (strcpy 0x11AF44)
DEMO_FLAG = 0x00228722
DEMO_TRACK_A, DEMO_TRACK_B, DEMO_REVERSE = GP + 0x1306, 0x002288B0, 0x002288B1
RACERS = GP + 0xA80
# --ai-driver: racer table entry (gp+0xA80 + 8*i) byte +1 = controller port of a human racer, 0xFF = CPU (the race
# setup func_001877D0 writes 0xFF for every CPU slot). Setting it to 0xFF for the human slot at the setup's single
# `jr ra` (shared by single race / championship / demo) was meant to spawn that car with the CPU driver.
# RESULT (2026-11-20): with no human slot the championship aborts the race (state 4->5->1) back to the name screen.
# Also tried: car object +0xC6 type 1 -> 7 at runtime (no effect, car stays still). Still open.
# (+7 bit 2 is NOT the AI flag: it only makes the loader drop a texture mip level, GP8(-0x14A0) in func_00128090.)
AI_HOOK = 0x00188EC0
AI_HOOK_ON = False   # set by race_session when --ai-driver is armed (navigate() must service the hook too)

# ---- --ai-driver v2: run the game's own CPU-driver routines on the human car (RAM code patch) ----
# Per frame, func_0017AE50 updates human cars via func_00174D00 (pad -> controls in car+0xEC: +0x34 flags,
# +0x38 steer, +0x3C throttle, +0x40) and CPU cars via the AI list gp+0x1178 (linked by car+0x15C, AI struct at
# car+0x158): func_00178140 + func_00178C90 (path following) per car, then `jal func_001760B0` at 0x17B0D8
# (steer ai+0x2C, throttle ai+0x34, gear ai+0x38), then a loop copies those into car+0xEC.
# The stub replaces that jal: for the human car gp+0xBB0 it swaps in a private AI struct (built once per race by a
# RAM copy of func_00179E50 without its list link and without func_00175790 = full car init), makes the AI list
# just [human], runs the three AI routines, copies the controls like the game's loop, restores everything, then
# calls func_001760B0 for the real CPU list as the original did.
AI_PATCH_AT = 0x0017B0D8           # jal 0x1760B0 (delay slot: a0 = dt)
AI_STUB = 0x000F4000               # free RAM (0xF0000 mailbox, 0xF1000-0xF3FFF difftest VU dump)
AI_INIT_COPY = 0x000F4800          # func_00179E50 copy (0x68C bytes)
AI_DATA = 0x000F5000               # +0 ai struct, +4 enable, +8 car, +0xC last race clock, +0x10 runs,
                                   # +0x14 saved list head, +0x18 saved car+0x15C, +0x1C inits


def _asm(base: int, prog: list) -> bytes:
    """Tiny MIPS (R5900) assembler for the AI stub. prog items: label strings or (mnemonic, *operands)."""
    R = {"zero": 0, "v0": 2, "v1": 3, "a0": 4, "a1": 5, "a2": 6, "t0": 8, "t1": 9, "t2": 10,
         "s0": 16, "s1": 17, "s2": 18, "s3": 19, "gp": 28, "sp": 29, "ra": 31}
    labels, pc = {}, base
    for it in prog:
        if isinstance(it, str):
            labels[it] = pc
        else:
            pc += 4
    out, pc = [], base
    I = lambda op, rs, rt, imm: (op << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)  # noqa: E731
    for it in prog:
        if isinstance(it, str):
            continue
        m, *o = it
        if m in ("lw", "sw", "lbu", "sb", "lq", "sq", "lwc1", "swc1"):
            op = {"lw": 0x23, "sw": 0x2B, "lbu": 0x24, "sb": 0x28, "lq": 0x1E, "sq": 0x1F, "lwc1": 0x31, "swc1": 0x39}[m]
            rt = int(o[0][1:]) if m in ("lwc1", "swc1") else R[o[0]]
            w = I(op, R[o[2]], rt, o[1])
        elif m in ("addiu", "ori"):
            w = I({"addiu": 9, "ori": 0xD}[m], R[o[1]], R[o[0]], o[2])
        elif m == "lui":
            w = I(0xF, 0, R[o[0]], o[1])
        elif m in ("beq", "bne"):
            w = I({"beq": 4, "bne": 5}[m], R[o[0]], R[o[1]], (labels[o[2]] - pc - 4) >> 2)
        elif m == "jal":
            t = labels[o[0]] if isinstance(o[0], str) else o[0]
            w = (3 << 26) | ((t >> 2) & 0x3FFFFFF)
        elif m == "move":
            w = (R[o[1]] << 21) | (R[o[0]] << 11) | 0x21          # addu rd, rs, zero
        elif m == "slt":                                            # rd = rs < rt
            w = (R[o[1]] << 21) | (R[o[2]] << 16) | (R[o[0]] << 11) | 0x2A
        elif m == "jr":
            w = (R[o[0]] << 21) | 8
        elif m == "div.s":                                          # fd = fs / ft
            w = 0x46000003 | (int(o[2][1:]) << 16) | (int(o[1][1:]) << 11) | (int(o[0][1:]) << 6)
        elif m == "nop":
            w = 0
        else:
            raise ValueError(m)
        out.append(w.to_bytes(4, "little")); pc += 4
    return b"".join(out)


def _ai_stub() -> bytes:
    hi, lo = AI_DATA >> 16, AI_DATA & 0xFFFF
    return _asm(AI_STUB, [
        ("addiu", "sp", "sp", -0x60),
        ("sq", "ra", 0x00, "sp"), ("sq", "s0", 0x10, "sp"), ("sq", "s1", 0x20, "sp"),
        ("sq", "s2", 0x30, "sp"), ("sq", "s3", 0x40, "sp"),
        ("move", "s0", "a0"),
        ("lui", "s3", hi), ("ori", "s3", "s3", lo),
        ("lw", "t0", 4, "s3"), ("beq", "t0", "zero", "cpu"), ("nop",),
        ("lw", "s1", 0xBB0, "gp"), ("beq", "s1", "zero", "cpu"), ("nop",),
        ("lw", "t0", 0x10, "s3"), ("addiu", "t0", "t0", 1), ("sw", "t0", 0x10, "s3"),
        # new race (other car object, or race clock gp+0xBC8 went backwards) -> build a fresh AI struct
        ("lw", "t0", 0xBC8, "gp"), ("lw", "t1", 0x0C, "s3"), ("sw", "t0", 0x0C, "s3"),
        ("slt", "t2", "t0", "t1"),
        ("bne", "t2", "zero", "init"), ("nop",),
        ("lw", "t1", 8, "s3"), ("bne", "t1", "s1", "init"), ("nop",),
        ("lw", "t0", 0, "s3"), ("bne", "t0", "zero", "run"), ("nop",),
        "init",
        ("sw", "s1", 8, "s3"),
        ("lw", "t0", 0x1C, "s3"), ("addiu", "t0", "t0", 1), ("sw", "t0", 0x1C, "s3"),
        ("lw", "s2", 0x158, "s1"),
        ("move", "a0", "s1"), ("jal", AI_INIT_COPY), ("move", "a1", "zero"),
        ("lw", "t0", 0x158, "s1"), ("sw", "t0", 0, "s3"), ("sw", "s2", 0x158, "s1"),
        "run",
        ("lw", "s2", 0x158, "s1"),
        ("lw", "t0", 0, "s3"), ("sw", "t0", 0x158, "s1"),
        ("lw", "t1", 0x1178, "gp"), ("sw", "t1", 0x14, "s3"),
        ("lw", "t2", 0x15C, "s1"), ("sw", "t2", 0x18, "s3"),
        ("sw", "zero", 0x15C, "s1"), ("sw", "s1", 0x1178, "gp"),
        ("lw", "t0", 0x10C, "s1"), ("bne", "t0", "zero", "ai"), ("nop",),
        ("jal", 0x00178140), ("move", "a0", "s1"),
        ("move", "a1", "s0"), ("jal", 0x00178C90), ("move", "a0", "s1"),
        "ai",
        ("jal", 0x001760B0), ("move", "a0", "s0"),
        # copy controls exactly like the game's loop after 0x17B0E0
        ("lw", "a1", 0xEC, "s1"), ("lw", "a2", 0x158, "s1"),
        ("lbu", "v1", 0x38, "a2"), ("lwc1", "f0", 0x34, "a2"),
        ("addiu", "t0", "zero", 2), ("bne", "v1", "t0", "g1"), ("addiu", "t1", "zero", 3),
        ("beq", "zero", "zero", "g3c"), ("nop",),
        "g1",
        ("addiu", "t0", "zero", 1), ("bne", "v1", "t0", "g0"), ("addiu", "t1", "zero", 5),
        ("beq", "zero", "zero", "g3c"), ("nop",),
        "g0",
        ("bne", "v1", "zero", "gdone"), ("addiu", "t1", "zero", 1),
        ("addiu", "t1", "zero", 9), ("swc1", "f0", 0x40, "a1"),
        ("beq", "zero", "zero", "gdone"), ("nop",),
        "g3c",
        ("swc1", "f0", 0x3C, "a1"),
        "gdone",
        ("sb", "t1", 0x34, "a1"),
        ("lwc1", "f1", 0x2C, "a2"), ("lwc1", "f0", 0x4C, "a1"),
        ("div.s", "f0", "f1", "f0"), ("swc1", "f0", 0x38, "a1"),
        # restore the human car and the CPU list
        ("lw", "t1", 0x14, "s3"), ("sw", "t1", 0x1178, "gp"),
        ("lw", "t2", 0x18, "s3"), ("sw", "t2", 0x15C, "s1"),
        ("sw", "s2", 0x158, "s1"),
        "cpu",
        ("jal", 0x001760B0), ("move", "a0", "s0"),
        ("lq", "ra", 0x00, "sp"), ("lq", "s0", 0x10, "sp"), ("lq", "s1", 0x20, "sp"),
        ("lq", "s2", 0x30, "sp"), ("lq", "s3", 0x40, "sp"),
        ("jr", "ra"), ("addiu", "sp", "sp", 0x60),
    ])


def install_ai_driver(c) -> str:
    """Call while the EE is paused at a breakpoint it hit itself (before the race code first runs)."""
    from ps2tr import binary
    img = binary.image()
    init = bytearray(img.read(0x00179E50, 0x690))
    for off in (0x1C, 0x20, 0x24):     # sw v0,0x15C(a0) / jal func_00175790 / sw s2,0x1178(gp) -> nop
        init[off:off + 4] = bytes(4)
    stub = _ai_stub()
    assert len(stub) <= AI_INIT_COPY - AI_STUB
    old = c.read(AI_PATCH_AT, 4)
    if old != (0x0C05D82C).to_bytes(4, "little"):
        return f"AI patch site holds {old.hex()} (expected jal 0x1760B0): NOT installed"
    c.write(AI_INIT_COPY, bytes(init))
    c.write(AI_STUB, stub)
    c.write(AI_DATA, (0).to_bytes(4, "little") + (1).to_bytes(4, "little") + bytes(0x18))
    c.write(AI_PATCH_AT, ((3 << 26) | (AI_STUB >> 2)).to_bytes(4, "little"))
    return f"AI driver stub installed ({len(stub)} B at {AI_STUB:06X}, init copy at {AI_INIT_COPY:06X})"


def ai_status(c) -> str:
    d = c.read(AI_DATA, 0x20)
    w = lambda o: int.from_bytes(d[o:o + 4], "little")  # noqa: E731
    car = w(8)
    s = f"ai stub runs={w(0x10)} inits={w(0x1C)} car={car:06X} ai={w(0):06X}"
    if car:
        ec = int.from_bytes(c.read(car + 0xEC, 4), "little")
        if 0x100000 <= ec < 0x2000000:
            import struct
            fl, st, th = c.read(ec + 0x34, 1)[0], *struct.unpack("<ff", c.read(ec + 0x38, 8))
            px, py, pz = struct.unpack("<fff", c.read(car + 0x40, 12))
            s += f" ctl flags={fl:02X} steer={st:+.2f} thr={th:.2f} pos=({px:.1f},{pz:.1f})"
    return s


def ai_takeover(c) -> str:
    n = c.read(RACERS, 1)[0]
    if not 0 < n <= 8:
        return f"racer count {n}?"
    tab = bytearray(c.read(RACERS, 8 * n))
    before = [tab[i * 8 + 1] for i in range(n)]
    for i in range(n):
        tab[i * 8 + 1] = 0xFF
    c.write(RACERS + 1, bytes(tab[1:]))   # leave byte 0 (the racer count) alone
    return f"AI driver: racers={n} port(+1) {before} -> {[tab[i * 8 + 1] for i in range(n)]}"


def service_hook(c):
    """navigate() runs without the sampling loop: answer the AI hook there so the EE is not left paused."""
    if not AI_HOOK_ON or NAV_THREADED:
        return
    st = c.status()
    if st.get("paused") and int(st["pc"], 16) == AI_HOOK:
        log(ai_takeover(c)); c.resume()


NAV_THREADED = False   # True while navigation runs in a thread next to the sampling loop (--sample-nav / --script)


def intro_script(c, until: float) -> bool:
    """--script intro: no menu navigation; only answer the memory-card dialog with CROSS so the boot FMVs (EA logo,
    intro movie) and then the title/attract loop play on their own while the sampling loop runs. Ends at `until`."""
    while time.time() < until:
        state, _ = screen_state()
        if state == "memcard":
            press(c, ["CROSS"], after=2)
        else:
            time.sleep(2.0)
    return True


FE_PTR = 0x001F28FC      # *(gp+0x120C): front-end state (s16 [0] current screen, [1] previous, [2] next; -1 = none)
FE_SCREENS = [200, 300, 400, 500, 700, 800, 900, 1000, 1100, 1200, 1300, 1400, 1500, 1600, 1700, 1800, 1900, 2000]
# FUN_00183c10 dispatch: 100 001898F0, 200 00189D50, 300 0018A360, 400 0018A700, 500 0018ADD0, 600 0019B7D0 (FMV),
# 700 0018B3B0, 800 0018DA30 (memory card), 900 0018E540, 1000 001901C0, 1100 00190D00, 1200 00191A80,
# 1300 001948B0 (StuntChallenge), 1400 001971E0, 1500 00199360, 1600 0018FA40, 1700 0019A3A0, 1800 0019AE10,
# 1900 00197E60, 1974 race (demo/attract), 2000 0019BA80.
TOUR_MOVIES = ["intro", "credits", "payoff"]   # FUN_0019b7d0: 0 INTRO.FLM, 1 CREDITS.FLM, 2 PAYOFF.FLM
TOUR_BUTTONS = ["UP", "DOWN", "LEFT", "RIGHT"] * 4 + ["CROSS", "CROSS", "TRIANGLE", "SQUARE", "CIRCLE", "L1", "R1"]


def fe_state(c) -> tuple[int, int, int]:
    ptr = int.from_bytes(c.read(FE_PTR, 4), "little")
    if not 0x100000 <= ptr < 0x2000000:
        return (-9, -9, -9)
    raw = c.read(ptr, 6)
    return tuple(int.from_bytes(raw[i:i + 2], "little", signed=True) for i in (0, 2, 4))


def fe_goto(c, screen: int, movie_mode: int | None = None, movie_idx: int | None = None):
    """Ask the front-end loop to fade to `screen` (writes the 'next screen' field; data write, safe while running).
    Screen 600 (FMV): movie_mode = byte at +0xAFC (0 = movie list, 0xFF = play PAYOFF, 0xFE = play INTRO then
    main menu); movie_idx = list cursor (byte at +8)."""
    ptr = int.from_bytes(c.read(FE_PTR, 4), "little")
    if movie_mode is not None:
        c.write(ptr + 0xAFC, bytes([movie_mode]))
    if movie_idx is not None:
        c.write(ptr + 8, bytes([movie_idx]))
    c.write(ptr + 4, (screen & 0xFFFF).to_bytes(2, "little"))


def tour_focus(a, screen: int, timeout: float = 12.0):
    """Ask the sampling loop to arm the unsampled subtree of `screen` (work/targets/screens.json) at its next
    breakpoint stop, and wait until it did (so the screen's init code is armed before we switch to it)."""
    if not hasattr(a, "screen_map"):
        f = ROOT / "work" / "targets" / "screens.json"
        a.screen_map = {int(k): {int(x, 16) for x in v} for k, v in json.loads(f.read_text()).items()} if f.exists() else {}
    want = a.screen_map.get(screen)
    if not want:
        return
    n0 = getattr(a, "n_focus", 0)
    a.focus_keep = want; a.focus = want; a.rot_req = True
    t0 = time.time()
    while getattr(a, "n_focus", 0) == n0 and time.time() - t0 < timeout:
        time.sleep(0.2)


def tour_script(c, a, until: float) -> bool:
    """--script tour: reach the main menu, then visit every front-end screen (FE_SCREENS) and the three FMVs by
    poking the front-end 'next screen' field, pressing random menu buttons on each for --tour-seconds. Progress
    (a.tour_idx) survives relaunches. Returns False when a race was entered by accident (session ends)."""
    rng = random.Random()
    if not reach_main_menu(c):
        log("tour: never reached the main menu"); return True
    items = [("screen", x) for x in FE_SCREENS] + [("movie", m) for m in TOUR_MOVIES]
    (ROOT / "work" / "tour").mkdir(exist_ok=True)
    while time.time() < until and a.tour_idx < len(items) * a.tour_rounds:
        kind, what = items[a.tour_idx % len(items)]
        a.tour_idx += 1
        if kind == "movie":
            tour_focus(a, 600)
            c.write(0x00228723, b"\x01")           # unlock the 3rd list entry (PAYOFF)
            if what == "intro":
                fe_goto(c, 600, movie_mode=0xFE)
            elif what == "payoff":
                fe_goto(c, 600, movie_mode=0xFF)
            else:                                   # credits: movie list, cursor on entry 1, CROSS
                fe_goto(c, 600, movie_mode=0, movie_idx=1)
                time.sleep(4); press(c, ["CROSS"], hold=0.1, after=1.0)
            time.sleep(6)
            log(f"tour: movie {what}: fe={fe_state(c)} " + drive.shot(str(ROOT / "work" / "tour" / f"movie_{what}.png")))
            t_end = min(until, time.time() + a.tour_movie_seconds)
            while time.time() < t_end:
                time.sleep(2)
            press(c, ["START"], hold=0.1, after=1.5); press(c, ["CROSS"], hold=0.1, after=1.5)   # skip the rest
            fe_goto(c, 100); time.sleep(3)
            continue
        tour_focus(a, what)
        fe_goto(c, what); time.sleep(4)
        st = fe_state(c)
        log(f"tour: screen {what}: fe={st} " + drive.shot(str(ROOT / "work" / "tour" / f"s{what}.png")))
        t_end = min(until, time.time() + a.tour_seconds)
        while time.time() < t_end:
            press(c, [rng.choice(TOUR_BUTTONS)], hold=0.1, after=rng.uniform(0.5, 1.2))
            cur = fe_state(c)[0]
            if cur == 1974 or c.read(RACE_STATE, 1)[0] in (1, 2):
                log(f"tour: screen {what} led into a race/load (fe={fe_state(c)}): ending the session")
                return False
        fe_goto(c, 100); time.sleep(3)
    log(f"tour: done ({a.tour_idx}/{len(items) * a.tour_rounds} items)")
    return True


def memcard_script(c, a, until: float) -> bool:
    """--script memcard: on the memory-card screen (800: Load / Save / Exit, cursor on Exit) overwrite the save
    (UP, X, 'overwrite existing file?' LEFT=Yes, X -> 'Saved Successfully') then load it (UP UP, X, 'Loading will
    replace all current data' LEFT=Yes, X -> 'Loaded Successfully'); repeat until `until` (work/mc/montage.png)."""
    if not reach_main_menu(c):
        log("memcard: never reached the main menu"); return True
    rounds = 0
    while time.time() < until:
        tour_focus(a, 800)
        for seq, tag in ((["UP", "CROSS", "LEFT", "CROSS"], "save"), (["UP", "UP", "CROSS", "LEFT", "CROSS"], "load")):
            fe_goto(c, 800); time.sleep(5)
            for b in seq:
                press(c, [b], hold=0.1, after=2.0)
            time.sleep(8)
            if rounds == 0:
                log(f"memcard: {tag}: fe={fe_state(c)} " + drive.shot(str(ROOT / "work" / f"campaign_mc_{tag}.png")))
        fe_goto(c, 100); time.sleep(3)
        rounds += 1
    log(f"memcard: {rounds} save+load rounds")
    return True


def load_targets(spec: str) -> set[int]:
    """--targets: comma list of files (one hex address per line, e.g. work/targets/B.txt) and/or hex addresses."""
    out: set[int] = set()
    for part in (x.strip() for x in spec.split(",") if x.strip()):
        p = Path(part)
        if not p.exists() and (ROOT / part).exists():
            p = ROOT / part
        if p.exists():
            out |= {int(l.split()[0], 16) for l in p.read_text().splitlines() if l.strip() and not l.startswith("#")}
        else:
            out.add(int(part, 16))
    return out


RACE_STATE = GP + 0xAF4    # 4 menus+race, 11 race end/results, 1-2 loading (13 seen in race loop, func_001670A0)


def demo_override(c, a, idx: int):
    """Called at DEMO_SETUP_RET: force track --demo-tracks[idx] / car / reverse for the demo being set up."""
    if c.read(DEMO_FLAG, 1)[0] != 1:
        return None
    old = (c.read(DEMO_TRACK_B, 1)[0], c.read(DEMO_REVERSE, 1)[0], c.read(RACERS + 2, 1)[0])
    if a.demo_tracks:
        t = a.demo_tracks[idx % len(a.demo_tracks)]
        c.write(DEMO_TRACK_A, t.to_bytes(2, "little")); c.write(DEMO_TRACK_B, bytes([t]))
    if a.demo_reverse is not None:
        c.write(DEMO_REVERSE, bytes([a.demo_reverse]))
    if a.demo_car is not None:
        c.write(RACERS + 2, bytes([a.demo_car]))
    new = (c.read(DEMO_TRACK_B, 1)[0], c.read(DEMO_REVERSE, 1)[0], c.read(RACERS + 2, 1)[0])
    log(f"demo setup: list #{idx} attempt {a.demo_attempts + 1}: track/reverse/car0 {old} -> {new} "
        f"(racers={c.read(RACERS, 1)[0]})")
    return new[0]


def _dump_vu0_safe(c, pc: int, gpr: list[int]) -> tuple[bytes, bytes, dict]:
    """difftest.dump_vu0 without its freeze: the dump code runs with interrupts enabled, so an interrupt handler can
    hit a sampling breakpoint (or the doorbell) mid-dump. The original treated that as failure and set the PC back,
    abandoning the handler with EXL set -> the EE wedged a few seconds later. Here such stops are resumed until the
    dump reaches its end breakpoint; registers/PC are only restored while the EE is inside the dump code."""
    code, end = difftest.VU_DUMP_CODE, difftest.VU_DUMP_END
    c.write(code, b"".join(w.to_bytes(4, "little") for w in difftest.VU_DUMP))
    c.bp_set(end, temporary=False)
    c.set_pc(code)
    t_end = time.time() + 5; stops = []
    try:
        while True:
            c.resume()
            if not c.wait_paused(max(0.2, t_end - time.time())):
                raise RuntimeError(f"VU0 dump still running after 5 s (stops {stops})")
            p = c.pc()
            if p == end:
                break
            stops.append(f"{p:08X}")          # another breakpoint inside an interrupt handler: let it finish
            if len(stops) > 50 or time.time() > t_end:
                raise RuntimeError(f"VU0 dump kept stopping elsewhere: {stops[:6]}")
        buf = c.read(difftest.VU_DUMP_BUF, 0x2000)
        hw = difftest.hw_values(c.read(difftest.HW_DUMP_BUF, 8 * len(difftest.HW_REGS)))
    finally:
        if not c.is_paused():
            c.pause(); c.wait_paused(5)        # last resort ('pause' from the server thread)
        c.bp_remove(end)
        p = c.pc()
        if not code <= p <= end:
            raise TimeoutError(f"VU0 dump abandoned outside its code (pc={p:08X}): state unsafe, relaunch")
        for r in (8, 9, 10, 11):
            c.write_reg(0, r, gpr[r])
        c.set_pc(pc)
    if stops:
        trail(f"vu0 dump {pc:08X}: resumed past {len(stops)} stop(s) {stops[:3]}")
    return buf[:0x1000], buf[0x1000:], hw


difftest.dump_vu0 = _dump_vu0_safe   # capture() looks it up as a module global


CRASH_FILE = ROOT / "work" / "difftest" / "_crash.json"   # function -> number of crashes while it was armed
budget_hits: dict[int, int] = {}   # function -> captures that blew the instruction budget (skipped after 3)
_trail: deque = deque(maxlen=16)


def trail(msg: str):
    """Recent harness actions, dumped to the log when the emulator freezes/disconnects."""
    _trail.append(time.strftime("%H:%M:%S ") + msg)


def rotate(c, a, armed: dict, pending: list, cnt: dict, now: float) -> list:
    """Retire breakpoints silent for a full period, top up to the batch size. Call ONLY while the EE is paused by a
    breakpoint (doorbell or sample hit): set/remove_breakpoint on a running EE pause it from the server thread."""
    stale = [f for f, t in armed.items() if now - t > a.rotate]
    pending = [f for f in pending if cnt[f] < a.samples and f not in armed]
    focus = getattr(a, "focus", None)
    if focus is not None:
        # --script tour asked for a focus switch (next screen's subtree): retire everything else, those first
        stale = [f for f in armed if f not in focus]
        pending = [f for f in pending if f in focus] + [f for f in pending if f not in focus]
        a.focus = None; a.n_focus = getattr(a, "n_focus", 0) + 1
    elif getattr(a, "focus_keep", None):
        stale = [f for f in stale if f not in a.focus_keep]
        pending = [f for f in pending if f in a.focus_keep] + [f for f in pending if f not in a.focus_keep]
    room = max(0, a.batch - len(armed) + len(stale))
    fresh = pending[:room]
    # fewer candidates than room (small --targets lists): keep silent ones armed instead of leaving slots empty
    # (before 11-21 16:30 every breakpoint was dropped each other rotation: armed alternated 0 / N)
    keep = stale[:max(0, room - len(fresh))]
    stale = stale[len(keep):]
    for f in keep:
        armed[f] = now
    pending = pending[len(fresh):] + stale
    for f in stale:
        c.bp_remove(f); armed.pop(f, None)
    for f in fresh:
        c.bp_set(f, temporary=False); armed[f] = now
    trail(f"rotate -{len(stale)} +{len(fresh)} armed={len(armed)}")
    return pending


PLAYER_CAR = GP + 0xBB0       # player 1 car struct pointer (gp+0xBB4 = player 2)
POWERUP_HOLD = {0: 36000, 1: 36000, 2: 36000, 3: 36000, 4: 12000, 5: 36000, 6: 36000, 7: 36000, 8: 36000, 9: 36000,
                10: 36000, 11: 36000}   # DAT_001eb7e4 + type*12: how long a picked-up power-up is held


def powerup_poke(c, a):
    """--powerup-poke: when the player car's first power-up slot is empty, put the next type of the list in it (what
    a pickup does: car+0x134 type, +0x124 hold time, +0x12C charge), so the HUMAN driver's random fire presses run
    FUN_0017f790 -> FUN_0017f500 for that type (charged shots 0/2/3/7 -> FUN_00147150, 4 = random -> FUN_001d4340,
    5 -> FUN_00146f50, 11 -> FUN_0017f0e0). Only for human cars (car+0xC6 == 1): those branches need one."""
    car = int.from_bytes(c.read(PLAYER_CAR, 4), "little")
    if not 0x00100000 <= car < 0x02000000:
        return
    slot, human = c.read(car + 0x134, 1)[0], c.read(car + 0xC6, 1)[0]
    if slot != 0xFF:
        return
    ty = a.powerup_poke[a.pu_idx % len(a.powerup_poke)]; a.pu_idx += 1
    c.write(car + 0x124, POWERUP_HOLD.get(ty, 36000).to_bytes(4, "little"))
    c.write(car + 0x12C, bytes(4))
    c.write(car + 0x134, bytes([ty]))
    if a.pu_idx <= 24 or a.pu_idx % 50 == 0:
        rc = int.from_bytes(c.read(GP + 0xAD0, 4), "little")   # race config (+0x28 == 1: timed mode, FUN_00174d00)
        mode = int.from_bytes(c.read(rc + 0x28, 4), "little") if 0x100000 <= rc < 0x2000000 else -1
        log(f"powerup poke #{a.pu_idx}: type {ty} -> car {car:08X} (human flag +0xC6={human}, race cfg +0x28={mode})")


class _Relaunch(Exception):
    """Session is alive but stuck (not an emulator crash): restart it without blaming armed functions."""


def poke_at(c, a, pc: int) -> list:
    """--poke-at: memory writes applied at FUNC's entry before its capture (expressions over the entry GPRs)."""
    done = []
    for spec in getattr(a, "poke_at", []):
        func, rest = spec.split(":", 1)
        if int(func, 16) != pc:
            continue
        lhs, val = rest.rsplit("=", 1)
        expr, size = lhs.rsplit(":", 1)
        R = [int(x) & 0xFFFFFFFF for x in c.regs(0)]
        rd32 = lambda x: int.from_bytes(c.read(x & 0xFFFFFFFF, 4), "little")
        addr = eval(expr, {"R": R, "rd32": rd32}) & 0xFFFFFFFF
        c.write(addr, int(val, 0).to_bytes(int(size), "little"))
        done.append(f"{addr:08X}:{size}={val}")
    return done


def race_session(a, rng, cnt, skip, crashes, deadline) -> int:
    """One PCSX2 session: launch, navigate, race with random input while sampling. Returns new samples.
    Breakpoints are only ever changed while the EE sits at a breakpoint it hit itself (see PCSX2.safe_pause)."""
    global AI_HOOK_ON, NAV_THREADED
    armed: dict[int, float] = {}
    no_arm = {drive.SCE_PAD_READ, DEMO_SETUP_RET, AI_HOOK}
    pending = [f for f, v in sorted(cnt.items()) if v < a.samples and f"{f:08X}" not in skip
               and crashes.get(f"{f:08X}", 0) < a.max_crashes and f not in no_arm
               and (not a.target_set or f in a.target_set)]
    rng.shuffle(pending)
    box = {"pending": pending}
    # boot-armed targets can hit in the menus: then the sampling loop must already run -> threaded navigation
    threaded = a.sample_nav or a.script in ("intro", "tour", "memcard") or bool(a.target_set)

    def boot_arm(cb):   # the EE is paused at the first instructions of the game ELF: arm a batch before it runs
        box["pending"] = rotate(cb, a, armed, box["pending"], cnt, time.time())
        log(f"boot: armed {len(armed)} breakpoints before the game runs ({len(box['pending'])} more pending)")
    proc, stop, c = drive.launch(keep_alive=False, on_paused=boot_arm if threaded else None,
                                 start_paused=threaded and not a.no_start_paused)
    pending = box["pending"]
    nav = {"done": True, "ok": True}
    n_new = 0
    _trail.clear()
    race_t0 = None; demo_track = a.track
    try:
        if a.demo:
            # attract mode: never touch the pad, the title screen starts CPU-only demo races on its own
            if not reach_main_menu(c):
                log("demo mode: never reached the main menu")
                return 0
            c.write(drive.MAILBOX, drive.pad_bytes(set()))
            log("demo mode: at main menu, idling (no input) for the attract demo")
            if not c.safe_pause(15):
                raise TimeoutError("doorbell never rang at the main menu")
            c.bp_set(DEMO_SETUP_RET, temporary=False); c.resume()
        if a.ai_driver and not a.demo:
            if not c.safe_pause(15):
                raise TimeoutError("doorbell never rang before navigation")
            log(install_ai_driver(c)); c.resume()
        if a.demo:
            pass
        elif threaded:
            # navigate in a thread on a second DebugServer connection (pad mailbox writes + screenshots only), so the
            # sampling loop below keeps answering breakpoints through the menus / boot movies
            nav["done"] = False; NAV_THREADED = True
            sess_end = min(deadline, time.time() + a.session_seconds)

            def nav_thread():
                c2 = None
                try:
                    c2 = drive.connect(10)
                    if a.script == "intro":
                        nav["ok"] = intro_script(c2, sess_end)
                    elif a.script == "tour":
                        nav["ok"] = tour_script(c2, a, sess_end)
                    elif a.script == "memcard":
                        nav["ok"] = memcard_script(c2, a, sess_end)
                    else:
                        nav["ok"] = navigate(c2, a.track, mode=a.mode, car=a.car, password=not a.no_password,
                                             cup=a.cup, car_class=a.car_class, difficulty=a.difficulty,
                                             powerups_off=a.powerups_off, mirror=a.mirror)
                except Exception as e:
                    log(f"navigation thread error: {type(e).__name__}: {e}"); nav["ok"] = False
                finally:
                    nav["done"] = True
                    if c2 is not None:
                        try:
                            c2.close()
                        except Exception:
                            pass
            threading.Thread(target=nav_thread, daemon=True).start()
        elif not navigate(c, a.track, mode=a.mode, car=a.car, password=not a.no_password, cup=a.cup, car_class=a.car_class,
                              difficulty=a.difficulty, powerups_off=a.powerups_off, mirror=a.mirror):
            log("navigation FAILED (never reached the race HUD)")
            drive.shot(str(ROOT / "work" / f"campaign_t{a.track}_navfail.png"))
            return 0
        else:
            log("in race: " + drive.shot(str(ROOT / "work" / f"campaign_t{a.track}_start.png")))
            if a.ai_driver:
                race_t0 = time.time()
        t0 = time.time(); t_rot = 0.0; t_in = 0.0; t_shot = time.time(); t_poke = 0.0; t_pu = 0.0
        last_cycles = None; t_cycles = time.time(); race_state = None; t_state = 0.0
        rung = None; n_rot = n_ring_miss = 0
        t_tap = 0.0; tap_on = False; t_load = time.time(); n_races = 0; n_tap = 0
        nav_wait = not nav["done"]
        try:
            while time.time() < deadline:
                now = time.time()
                if nav_wait and nav["done"]:
                    nav_wait = False; NAV_THREADED = False
                    if a.script in ("intro", "tour", "memcard"):
                        log(f"{a.script} script: session over (ok={nav['ok']})")
                        if a.script == "tour" and a.tour_idx >= (len(FE_SCREENS) + len(TOUR_MOVIES)) * a.tour_rounds:
                            a.list_done = True
                        break
                    if not nav["ok"]:
                        log("navigation FAILED (never reached the race HUD)")
                        drive.shot(str(ROOT / "work" / f"campaign_t{a.track}_navfail.png"))
                        break
                    log("in race: " + drive.shot(str(ROOT / "work" / f"campaign_t{a.track}_start.png")))
                    t_load = now
                    if a.ai_driver:
                        race_t0 = now
                    if a.script == "nav":
                        log("nav script: race reached, ending session"); break
                if a.ai_poke and now - t_poke > a.poke_every:
                    # hand the player car to the game's own CPU driver (re-applied: the game may reset it)
                    for addr, data in a.ai_poke:
                        c.write(addr, data)
                    t_poke = now
                if a.powerup_poke and not nav_wait and not a.demo and now - t_pu > a.poke_every:
                    powerup_poke(c, a); t_pu = now
                if nav_wait:
                    pass   # the navigation thread owns the pad
                elif a.ai_driver and not a.demo:
                    # the car drives itself; tap CROSS to click through results / next-race screens
                    if not tap_on and now - t_tap > a.tap_every:
                        # results screen (state 13/11): cursor starts on "Show Replay"; "Continue" asks
                        # "Continue: NO/YES ?" with NO selected -> DOWN, CROSS, RIGHT (YES), CROSS, repeat
                        btn = "CROSS"
                        if race_state in (11, 13):
                            btn = ("DOWN", "CROSS", "RIGHT", "CROSS")[n_tap % 4]
                            n_tap += 1
                            trail(f"results tap {btn}")
                            if n_tap <= 12:
                                drive.shot(str(ROOT / "work" / f"campaign_ai_res_{n_tap:02d}.png"))
                        else:
                            n_tap = 0
                        c.write(drive.MAILBOX, drive.pad_bytes({btn})); t_tap = now; tap_on = True
                    elif tap_on and now - t_tap > 0.15:
                        c.write(drive.MAILBOX, drive.pad_bytes(set())); tap_on = False
                    if now - t_load > a.stall_minutes * 60:
                        raise _Relaunch(f"no race load for {a.stall_minutes:g} min (stuck in a menu?)")
                elif not a.demo and not a.no_input and now - t_in > rng.uniform(0.2, 0.9):
                    c.write(drive.MAILBOX, random_input(rng)); t_in = now
                if rung is None and (now - t_rot > a.rotate or getattr(a, "rot_req", False)):
                    a.rot_req = False
                    c.ring(True); rung = now          # rotate at the next breakpoint stop (doorbell = next pad read)
                elif rung is not None and now - rung > 20:
                    c.ring(False); rung = None; t_rot = now; n_ring_miss += 1
                    trail("doorbell not answered in 20 s (no pad reads: loading?)")
                if now - t_shot > 30:
                    done = sum(1 for v in cnt.values() if v >= a.samples)
                    log(f"t={now - t0:.0f}s new={n_new} sampled={done}/{len(cnt)} armed={len(armed)} rot={n_rot} "
                        f"ring_miss={n_ring_miss} reconnects={c.reconnects} "
                        + drive.shot(str(ROOT / "work" / f"campaign_t{a.track}_last.png")))
                    t_shot = now
                    if a.ai_driver:
                        log("  " + ai_status(c))
                if (a.demo or a.ai_driver) and now - t_state > 1.0:
                    rs = c.read(RACE_STATE, 1)[0]
                    if rs != race_state:
                        log(f"race state {race_state} -> {rs} (track {demo_track})")
                        trail(f"race state {race_state}->{rs}")
                        if rs == 1:
                            t_load = now
                        # a race ends 4 -> 11 (results) -> 1 (next load); a mere load after the setup is < 90 s
                        if a.ai_driver and rs == 4 and race_state in (1, 2) and race_t0 is None:
                            race_t0 = now     # race loaded (championship: no setup hook in v2)
                        if race_state in (4, 11, 13) and rs == 1 and race_t0 is not None:
                            dur = now - race_t0
                            if dur >= a.demo_min_race and not a.demo:
                                n_races += 1; a.races_finished += 1; race_t0 = None
                                log(f"race FINISHED (AI driver): {dur:.0f}s after setup, {a.races_finished} so far "
                                    + drive.shot(str(ROOT / "work" / f"campaign_ai_finish_{a.races_finished % 10}.png")))
                            elif dur >= a.demo_min_race:
                                a.demo_finished += 1
                                log(f"demo race FINISHED naturally: track {demo_track}, {dur:.0f}s after setup "
                                    f"({a.demo_finished} finished so far)")
                                race_t0 = None
                                if a.demo_tracks:
                                    a.demo_idx += 1; a.demo_attempts = 0
                                    if a.demo_idx >= len(a.demo_tracks) * a.demo_rounds:
                                        log("demo track list done"); deadline = now; a.list_done = True
                            else:
                                log(f"  (4 -> 1 only {dur:.0f}s after demo setup: a load, not a race end)")
                        race_state = rs
                    t_state = now
                st = c.status()
                if not st.get("paused"):
                    cyc = st.get("cycles")
                    if cyc != last_cycles:
                        last_cycles, t_cycles = cyc, now
                    elif now - t_cycles > 15:
                        log(f"emulator frozen (cycles stuck at {cyc}, pc={st.get('pc')}): relaunching")
                        raise TimeoutError("EE frozen")
                    time.sleep(0.02); continue
                pc = int(st["pc"], 16)
                if rung is not None:
                    c.ring(False)
                if pc == AI_HOOK:
                    log(ai_takeover(c)); race_t0 = now; trail("ai takeover")
                elif a.demo and pc == DEMO_SETUP_RET:
                    if a.demo_tracks and a.demo_attempts >= a.demo_retries:
                        log(f"demo: track list #{a.demo_idx} never finished in {a.demo_attempts} attempts, skipping it")
                        a.demo_idx += 1; a.demo_attempts = 0
                    if a.demo_tracks and a.demo_idx >= len(a.demo_tracks) * a.demo_rounds:
                        log("demo track list done"); deadline = now; a.list_done = True
                    demo_track = demo_override(c, a, a.demo_idx); a.demo_attempts += 1; race_t0 = now
                    trail(f"demo setup track {demo_track}")
                elif pc in armed:
                    trail(f"capture {pc:08X}")
                    poked = poke_at(c, a, pc)
                    s = difftest.capture(c, pc, a.max_insns)
                    if poked:
                        s["poked"] = poked; log(f"poked at {pc:08X}: {poked}")
                    if not getattr(race_session, "vu_seen", False) and s.get("vu0_micro", "").strip("0"):
                        race_session.vu_seen = True
                        log(f"VU0 micro memory captured non-empty at {pc:08X} (vcallms functions testable)")
                    if s.get("vu0_err"):
                        log(f"VU0 dump error at {pc:08X}: {s['vu0_err']}")
                    if s.get("orig_err", "") and "Budget" in s["orig_err"]:
                        # a screen's first frames often wait on the IOP (loads): retry later frames before skipping
                        budget_hits[pc] = budget_hits.get(pc, 0) + 1
                        if budget_hits[pc] >= 3:
                            skip.add(f"{pc:08X}"); SKIP_FILE.write_text(json.dumps(sorted(skip)))
                            c.bp_remove(pc); armed.pop(pc, None); cnt[pc] = a.samples
                            log(f"skip {pc:08X}: {s['orig_err']} (3 budget hits)")
                        else:
                            armed[pc] = now
                            log(f"budget {pc:08X} (hit {budget_hits[pc]}/3): {s['orig_err']}")
                    else:
                        difftest.save_sample(pc, cnt[pc], s, {"t": round(now - t0, 1), "track": f"demo{demo_track}" if a.demo else a.track})
                        cnt[pc] += 1; n_new += 1; armed[pc] = now
                        if cnt[pc] >= a.samples:
                            c.bp_remove(pc); armed.pop(pc, None)
                elif pc != drive.SCE_PAD_READ:
                    trail(f"stopped at unexpected pc {pc:08X}")
                if rung is not None:
                    pending = rotate(c, a, armed, pending, cnt, time.time())
                    rung = None; t_rot = time.time(); n_rot += 1
                c.resume()
        except _Relaunch as e:
            log(f"relaunching session: {e} " + drive.shot(str(ROOT / "work" / "campaign_stalled.png")))
        except (ConnectionError, OSError, TimeoutError) as e:
            for f in armed:
                crashes[f"{f:08X}"] = crashes.get(f"{f:08X}", 0) + 1
            CRASH_FILE.write_text(json.dumps(crashes, indent=0))
            log(f"emulator crash/disconnect ({type(e).__name__}: {e}); {len(armed)} armed functions marked suspect")
            tb = [l.strip() for l in traceback.format_exc().splitlines() if l.strip().startswith(("File", "c.", "s =", "st ="))]
            log("  timeout trace: " + " | ".join(tb[-6:]))
            log("  last actions: " + " | ".join(_trail))
            alive = proc.poll() is None
            try:
                from ps2tr.pcsx2 import PCSX2
                c2 = PCSX2("127.0.0.1", 21512, timeout=10.0); st2 = c2.status(); c2.close()
                log(f"  after timeout: process alive={alive}, fresh connection OK, paused={st2.get('paused')} "
                    f"pc={st2.get('pc')} cycles={st2.get('cycles')}")
            except Exception as e2:
                log(f"  after timeout: process alive={alive}, fresh connection FAILED ({type(e2).__name__})")
    finally:
        AI_HOOK_ON = False; NAV_THREADED = False
        if a.demo and race_t0 is not None:
            log(f"  demo race on track {demo_track} cut short after {time.time() - race_t0:.0f}s: will be retried")
        stop.set()
        c.close()
        subprocess.run(["taskkill", "/F", "/T", "/PID", str(proc.pid)], capture_output=True)   # only OUR PCSX2
        try:
            proc.wait(10)
        except subprocess.TimeoutExpired:
            proc.kill()
    return n_new


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--track", type=int, default=0)
    ap.add_argument("--no-password", action="store_true", help="skip entering the unlock-all password")
    ap.add_argument("--mode", type=int, default=0, help="race-selection menu index (0 single,1 champ,2 stunt,3 showdown)")
    ap.add_argument("--car", type=int, default=0, help="RIGHT presses on the car screen")
    ap.add_argument("--difficulty", type=int, default=0, help="main menu Difficulty: 0 Forgiving, 1 Intense, 2 No Mercy")
    ap.add_argument("--powerups-off", action="store_true", help="main menu Power-Ups: Off")
    ap.add_argument("--mirror", action="store_true", help="Game Options Rear-View: Mirror instead of Look-Back")
    ap.add_argument("--car-class", type=int, default=0, help="DOWN presses on the car screen (0 Rookie, 1 Pro, 2 Elite)")
    ap.add_argument("--cup", type=int, default=0, help="--mode 1: RIGHT presses on the cup screen (0-12)")
    ap.add_argument("--targets", default="",
                    help="only arm these functions: comma list of files (hex address per line, work/targets/<bucket>.txt)"
                         " and/or hex addresses; also arms a first batch at the boot pause")
    ap.add_argument("--race-extra", default="",
                    help="extra random race buttons with per-input probability, e.g. START:0.02,SELECT:0.02,UP:0.05")
    ap.add_argument("--sample-nav", action="store_true",
                    help="navigate in a thread so breakpoints are sampled in the menus too (not only in the race)")
    ap.add_argument("--tour-seconds", type=float, default=40, help="--script tour: random input per screen")
    ap.add_argument("--tour-movie-seconds", type=float, default=90, help="--script tour: play each FMV this long")
    ap.add_argument("--tour-rounds", type=int, default=1, help="--script tour: visit the screen list this many times")
    ap.add_argument("--script", default="race", choices=["race", "intro", "nav", "tour", "memcard"],
                    help="race: navigate + race (default); intro: no navigation, only CROSS on the memory-card "
                         "dialog, boot movies/title play while sampling; nav: sample the menus, end at the race")
    ap.add_argument("--session-seconds", type=float, default=1e9,
                    help="threaded navigation (--script intro): end each session after this long (then relaunch)")
    ap.add_argument("--no-start-paused", action="store_true",
                    help="threaded runs: old boot pause (pc poll + pause) instead of StartPaused + ELF entry stop")
    ap.add_argument("--minutes", type=float, default=5)
    ap.add_argument("--samples", type=int, default=3)
    ap.add_argument("--batch", type=int, default=40)
    ap.add_argument("--rotate", type=float, default=20, help="retire breakpoints silent for this many seconds")
    ap.add_argument("--max-insns", type=int, default=300_000)
    ap.add_argument("--seed", type=int, default=None)
    ap.add_argument("--sessions", type=int, default=6, help="max relaunches (crash recovery / race end)")
    ap.add_argument("--demo", action="store_true",
                    help="no menus/no input: sample the attract-mode CPU demo races from the title screen")
    ap.add_argument("--poke-at", action="append", default=[], metavar="FUNC:EXPR:SIZE=VAL",
                    help="before capturing armed FUNC, write VAL (SIZE bytes) at EXPR (Python over R = the entry GPRs "
                         "and rd32(addr)), e.g. 001828A0:rd32(R[5]+8)+0x2c:1=0 - forces a never-recorded branch; "
                         "arm its callees too so the game itself calls them (live heap, unlike work/_harvest.py)")
    ap.add_argument("--ai-poke", action="append", default=[], metavar="ADDR=HEX",
                    help="after reaching the race, write these bytes (hex, little-endian as given) at ADDR, "
                         "e.g. the player car's human/CPU flag; repeatable")
    ap.add_argument("--powerup-poke", default="",
                    help="comma list of power-up types (0-11) given to the human player car whenever its slot is empty")
    ap.add_argument("--poke-every", type=float, default=2.0, help="seconds between re-applying --ai-poke")
    ap.add_argument("--no-input", action="store_true", help="send no random pad input during the race")
    ap.add_argument("--demo-tracks", default="", help="comma list of demo track ids (0-7) cycled per demo race")
    ap.add_argument("--demo-rounds", type=int, default=1, help="how many times to cycle --demo-tracks")
    ap.add_argument("--demo-reverse", type=int, default=None, help="force reverse flag (0/1) in demos")
    ap.add_argument("--demo-car", type=int, default=None, help="force car id of racer 0 in demos")
    ap.add_argument("--demo-min-race", type=float, default=90,
                    help="race state 4 -> 1 this long after the demo setup = race finished naturally (advance track)")
    ap.add_argument("--demo-retries", type=int, default=3, help="give up on a demo track after this many cut-short tries")
    ap.add_argument("--max-crashes", type=int, default=2,
                    help="never arm a function again once this many sessions died while it was armed")
    ap.add_argument("--ai-driver", action="store_true",
                    help="hand the player car to the CPU driver at the race setup "
                         "(see AI_HOOK notes); no random input, CROSS tapped through result screens")
    ap.add_argument("--tap-every", type=float, default=4.0, help="--ai-driver: seconds between CROSS taps")
    ap.add_argument("--stall-minutes", type=float, default=12, help="--ai-driver: relaunch if no race load for this long")
    a = ap.parse_args()
    a.races_finished = 0
    a.target_set = load_targets(a.targets) if a.targets else set()
    for kv in (x for x in a.race_extra.split(",") if x.strip()):
        k, v = kv.split(":"); RACE_EXTRA[k.strip().upper()] = float(v)
    a.tour_idx = 0
    if a.script == "nav":
        a.sample_nav = True
    a.demo_idx = a.demo_attempts = a.demo_finished = 0
    a.demo_tracks = [int(x) for x in a.demo_tracks.split(",") if x.strip()]
    a.ai_poke = [(int(k, 16), bytes.fromhex(v)) for k, v in (x.split("=", 1) for x in a.ai_poke)]
    a.powerup_poke = [int(x) for x in a.powerup_poke.split(",") if x.strip()]; a.pu_idx = 0
    if a.ai_poke and not a.no_input:
        a.no_input = True   # random input would fight the CPU driver
    rng = random.Random(a.seed)
    skip = set(json.loads(SKIP_FILE.read_text())) if SKIP_FILE.exists() else set()
    crashes = json.loads(CRASH_FILE.read_text()) if CRASH_FILE.exists() else {}
    cnt = counts()
    log(f"=== campaign mode={a.mode} car={a.car} track={a.track} minutes={a.minutes}: {sum(1 for v in cnt.values() if v >= a.samples)}/{len(cnt)} "
        f"functions already sampled, {len(skip)} skipped")
    deadline = time.time() + a.minutes * 60
    total = 0
    for sess in range(a.sessions):
        if time.time() >= deadline or getattr(a, "list_done", False):
            break
        try:
            n = race_session(a, rng, cnt, skip, crashes, deadline)
        except Exception as e:   # never let one bad session end the campaign silently
            n = 0
            log(f"session {sess} crashed: {type(e).__name__}: {e}")
            log("  " + " | ".join(l.strip() for l in traceback.format_exc().splitlines()[-8:]))
        total += n
        log(f"session {sess}: {n} new samples")
    done = sum(1 for v in cnt.values() if v >= a.samples)
    log(f"=== end track={a.track}: {total} new samples; {done}/{len(cnt)} functions sampled"
        + (f"; demo races finished naturally: {a.demo_finished}" if a.demo else "")
        + (f"; AI-driven races finished: {a.races_finished}" if a.ai_driver else ""))
    return 0


LOCK = ROOT / "work" / "campaign.lock"


def _pid_alive(pid: int) -> bool:
    out = subprocess.run(["tasklist", "/FI", f"PID eq {pid}", "/NH"], capture_output=True, text=True).stdout
    return str(pid) in out


def locked_main() -> int:
    """Two campaigns at once corrupt each other (each launch/cleanup kills the other's PCSX2): refuse to start."""
    if LOCK.exists():
        try:
            pid = int(LOCK.read_text().strip())
        except ValueError:
            pid = 0
        if pid and pid != os.getpid() and _pid_alive(pid):
            print(f"another campaign.py is running (pid {pid}, {LOCK}); kill its process tree first")
            return 3
    LOCK.write_text(str(os.getpid()))
    try:
        return main()
    except BaseException as e:
        log(f"campaign aborted: {type(e).__name__}: {e} | "
            + " | ".join(l.strip() for l in traceback.format_exc().splitlines()[-6:]))
        raise
    finally:
        LOCK.unlink(missing_ok=True)


if __name__ == "__main__":
    raise SystemExit(locked_main())
