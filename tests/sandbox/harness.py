"""Core PCSX2 Sandbox A/B Test Harness for Rumble Racing (SLUS_201.74).

Provides:
  - Dual-target scePadRead patching (patches both 0x0010EBF0 trampoline and its
    linked C target on SLUS_201.74.full.modded so C-to-C callers read the pad mailbox).
  - Dynamic symbol lookup from `mods/debug_sandbox/build/debug_mod.elf` so no
    mod-internal addresses are hardcoded.
  - Tick-accurate waiting via `G_RACE_TICKS` (0x001F22B8, 1200 Hz = 20 ticks/frame).
  - Clean Trainer Menu automation (set cursor/values + native button press) and
    deterministic car placement using the mod's own `teleport_car_to_saved`.
  - Rich EE RAM telemetry snapshots (rigid body physics, grounded wheels, stunts,
    active & held power-ups, particle emitters, HUD slots, sandbox pads/props, AI cars).
  - Optional F8/PrintWindow screenshot capture + perceptual pixel diff + side-by-side PNGs.
  - Structured A/B comparison engine with per-metric tolerances and Markdown/JSON reporting.
"""
from __future__ import annotations

import json
import math
import os
import struct
import subprocess
import sys
import threading
import time
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Callable

from elftools.elf.elffile import ELFFile

REPO_ROOT = Path(__file__).resolve().parents[2]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from tools import boot_check, drive  # noqa: E402
from ps2tr import load_config  # noqa: E402
from ps2tr.pcsx2 import PCSX2  # noqa: E402

MOD_ELF_DEFAULT = REPO_ROOT / "mods" / "debug_sandbox" / "build" / "debug_mod.elf"
ORIG_MODDED_ELF = REPO_ROOT / "work" / "SLUS_201.74.modded"
FULL_MODDED_ELF = REPO_ROOT / "work" / "SLUS_201.74.full.modded"
ORIG_RAW_ELF = Path(load_config()["inputs"]["elf"])  # single source of truth: config.toml [inputs].elf
FULL_RAW_ELF = REPO_ROOT / "work" / "SLUS_201.74.full"
INJECT_SCRIPT = REPO_ROOT / "mods" / "debug_sandbox" / "inject_mod.py"

# ---- Verified SLUS_201.74 Game Globals ----
GP = 0x001F16F0
G_GAME_STATE = 0x001F21E4       # u8: 4=running, 0xB=reloading/exiting
G_IS_FRONTEND = 0x001F21BE      # u8: 0=race, 1=frontend
G_RESTART_RACE = 0x001F21B3     # u8
G_PAUSE_FLAG = 0x001F2145       # s8: <0 unpaused
G_RACE_TICKS = 0x001F22B8       # s32: 1200 Hz race timer (20 ticks/frame @ 60Hz)
G_NUM_CARS = 0x001F2170         # u8
G_P1_CAR_ID = 0x001F2172        # u8
G_P1_CAR_CLASS = 0x001F2173     # u8
G_TRACK_LOC_IDX = 0x001F29F6    # s16
G_TRACK_FILENAME = 0x001F29B0   # char[16]
G_FE_CTX_PTR = 0x001F28FC       # u32
G_HUD_BASE_PTR = 0x001EEED0     # u32
G_P1_CAR_PTR = 0x001F22A0       # u32 (GP + 0xBB0)
G_CAR_COUNT_LIVE = 0x001F2270   # u32 (GP + 0xB80)
G_CAR_ARRAY_LIVE = 0x001F2280   # u32[8] (GP + 0xB90)
G_ACTOR_LIST_HEAD = 0x001F25F8  # u32
G_ACTIVE_CAM_PTR = 0x001F21AC   # u32 (best-effort)

# ---- Mod Symbol Loader ----
def load_mod_symbols(mod_elf: Path = MOD_ELF_DEFAULT) -> dict[str, int]:
    syms: dict[str, int] = {}
    with mod_elf.open("rb") as f:
        st = ELFFile(f).get_section_by_name(".symtab")
        for s in st.iter_symbols():
            val = s["st_value"]
            if s.name and val >= 0x01F40000:
                syms[s.name] = val & ~1
    return syms


def reinject_mods() -> None:
    """Re-inject the Debug Sandbox Mod into both original and full-C ELFs."""
    py = sys.executable
    for inp, out in ((ORIG_RAW_ELF, ORIG_MODDED_ELF), (FULL_RAW_ELF, FULL_MODDED_ELF)):
        cmd = [py, str(INJECT_SCRIPT), "--input", str(inp), "--output", str(out)]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode != 0:
            raise RuntimeError(f"inject_mod failed for {inp}:\n{res.stdout}\n{res.stderr}")


# ---- Test Definition & Registry ----
@dataclass
class Tolerance:
    """Comparison rule for a single telemetry metric."""
    kind: str = "abs"          # "exact" | "abs" | "rel" | "bool" | "set" | "info"
    value: float = 0.0         # allowed abs diff or rel fraction


@dataclass
class SandboxTest:
    name: str
    category: str
    description: str
    fn: Callable[["SandboxSession", "TestContext"], dict[str, Any]]
    tolerances: dict[str, Tolerance] = field(default_factory=dict)
    requires_clean_arena: bool = True
    requires_reload_after: bool = False
    screenshot_box: tuple[float, float, float, float] | None = None
    max_img_mad: float | None = None  # max mean absolute RGB diff (0..255) for screenshot A/B
    # Baseline expectations checked on the ORIGINAL build only: {metric: expected_value}. Overrides the
    # MECHANIC_FLAGS default (True). A/B agreement alone cannot prove the mechanic under test actually ran.
    expect: dict[str, Any] = field(default_factory=dict)


# Boolean metrics that mean "the mechanic under test fired". The original (retail) build MUST report True for
# them, otherwise both builds may agree on "nothing happened" and the A/B result is meaningless (INVALID).
MECHANIC_FLAGS = frozenset({
    "all_12_matched", "faster_than_baseline", "slowed_vs_normal", "blast_lifted_car", "hud_icon_active",
})


REGISTRY: list[SandboxTest] = []


def register_test(
    name: str,
    category: str,
    description: str,
    tolerances: dict[str, Tolerance] | None = None,
    requires_clean_arena: bool = True,
    requires_reload_after: bool = False,
    screenshot_box: tuple[float, float, float, float] | None = None,
    max_img_mad: float | None = None,
    expect: dict[str, Any] | None = None,
):
    def deco(fn: Callable[["SandboxSession", "TestContext"], dict[str, Any]]):
        REGISTRY.append(
            SandboxTest(
                name=name,
                category=category,
                description=description,
                fn=fn,
                tolerances=tolerances or {},
                requires_clean_arena=requires_clean_arena,
                requires_reload_after=requires_reload_after,
                screenshot_box=screenshot_box,
                max_img_mad=max_img_mad,
                expect=expect or {},
            )
        )
        return fn
    return deco


@dataclass
class TestContext:
    out_dir: Path
    take_shots: bool
    tag: str
    shots: list[str] = field(default_factory=list)

    def shot_path(self, suffix: str = "") -> Path:
        fname = f"{self.tag}_{suffix}.png" if suffix else f"{self.tag}.png"
        return self.out_dir / "shots" / fname


# ---- Live PCSX2 Sandbox Session ----
class SandboxSession:
    """Manages one PCSX2 session running a modded Rumble Racing ELF."""

    def __init__(self, elf_path: Path, show: bool = False, mod_elf: Path = MOD_ELF_DEFAULT):
        self.elf_path = Path(elf_path)
        self.show = show
        self.mod_elf = Path(mod_elf)
        self.syms = load_mod_symbols(mod_elf)
        self.proc: subprocess.Popen | None = None
        self.stop_event: threading.Event | None = None
        self.c: PCSX2 | None = None
        self._pad_target_extra: int | None = None
        self._in_sandbox_arena = True
        self._num_cars_cur = 1
        self._car_id_cur = 0
        self._car_class_cur = 0

    # -- Lifecycle --
    def start(self) -> None:
        cfg = load_config()
        p2 = cfg["pcsx2"]
        elf = os.path.normpath(os.path.abspath(str(self.elf_path)))
        disc = os.path.normpath(p2["disc"])
        exe = os.path.normpath(p2["exe"])

        subprocess.run(["taskkill", "/F", "/IM", "pcsx2-qt.exe"], capture_output=True)
        time.sleep(0.4)

        cmd = [exe, "-batch" if self.show else "-nogui", "-elf", elf, "--", disc]
        self.proc = subprocess.Popen(cmd)
        self.stop_event = threading.Event()
        if not self.show:
            threading.Thread(
                target=boot_check.hide_windows_forever,
                args=(self.proc.pid, self.stop_event, True),
                daemon=True,
            ).start()

        self.c = drive.connect(retries=60, delay=0.5)

        # Wait until ELF code is executing, then patch scePadRead (both trampoline & C target)
        t0 = time.time()
        while time.time() - t0 < 45:
            try:
                pc = self.c.pc()
                if 0x00100000 <= pc < 0x02000000:
                    break
            except Exception:
                pass
            time.sleep(0.15)

        self.c.pause()
        self.c.wait_paused(5.0)
        try:
            self._verify_overlay()
        except Exception:
            self.c.resume()
            raise
        self._patch_pad_dual()
        self.c.resume()

        # Direct-boot skips MC dialog & Frontend -> wait for Sandbox Arena + 3-2-1-GO!
        self.wait_race_ready(timeout=45.0, min_ticks=5400)

    def close(self) -> None:
        if self.stop_event:
            self.stop_event.set()
        if self.proc:
            try:
                self.proc.kill()
            except Exception:
                pass
        subprocess.run(["taskkill", "/F", "/IM", "pcsx2-qt.exe"], capture_output=True)
        self.proc = None
        self.c = None

    def _verify_overlay(self) -> None:
        """Fail fast if the mod overlay in this ELF was injected from a different build than `self.mod_elf`.

        Every `self.syms` address comes from `mod_elf`; a stale overlay would make harness reads/writes land on
        unrelated mod variables and blame the wrong build. Compares the mod's .text against live RAM.
        """
        assert self.c is not None
        with self.mod_elf.open("rb") as f:
            text = ELFFile(f).get_section_by_name(".text")
            addr, data = text["sh_addr"], text.data()
        live = b"".join(self.c.read(addr + off, min(4096, len(data) - off)) for off in range(0, len(data), 4096))
        if live != data:
            raise RuntimeError(
                f"Mod overlay in {self.elf_path.name} does not match {self.mod_elf.name} (stale injection). "
                "Re-run with --reinject (or mods/debug_sandbox/inject_mod.py for both ELFs)."
            )

    def _patch_pad_dual(self) -> None:
        assert self.c is not None
        stub = b"".join(w.to_bytes(4, "little") for w in drive.PAD_STUB)
        self.c.write(drive.MAILBOX, drive.pad_bytes(set()))
        w0 = self.r32(drive.SCE_PAD_READ)
        self._pad_target_extra = None
        if (w0 >> 26) == 2:  # MIPS j <target> trampoline on SLUS_201.74.full
            target = (w0 & 0x03FFFFFF) << 2
            if 0x00250000 <= target < 0x00400000:
                self._pad_target_extra = target
                self.c.write(target, stub)
        self.c.write(drive.SCE_PAD_READ, stub)

    # -- Low-Level Memory Helpers --
    def r8(self, addr: int) -> int:
        assert self.c is not None
        return self.c.read(addr, 1)[0]

    def rs8(self, addr: int) -> int:
        v = self.r8(addr)
        return v - 256 if v >= 128 else v

    def rs16(self, addr: int) -> int:
        assert self.c is not None
        return struct.unpack("<h", self.c.read(addr, 2))[0]

    def r16(self, addr: int) -> int:
        assert self.c is not None
        return struct.unpack("<H", self.c.read(addr, 2))[0]

    def r32(self, addr: int) -> int:
        assert self.c is not None
        return struct.unpack("<I", self.c.read(addr, 4))[0]

    def rs32(self, addr: int) -> int:
        assert self.c is not None
        return struct.unpack("<i", self.c.read(addr, 4))[0]

    def rf32(self, addr: int) -> float:
        assert self.c is not None
        return struct.unpack("<f", self.c.read(addr, 4))[0]

    def rfloats(self, addr: int, n: int) -> list[float]:
        assert self.c is not None
        return list(struct.unpack(f"<{n}f", self.c.read(addr, n * 4)))

    def rstr(self, addr: int, maxlen: int = 32) -> str:
        assert self.c is not None
        raw = self.c.read(addr, maxlen)
        nul = raw.find(b"\x00")
        if nul >= 0:
            raw = raw[:nul]
        return raw.decode("ascii", errors="replace")

    def w8(self, addr: int, val: int) -> None:
        assert self.c is not None
        self.c.write(addr, bytes([val & 0xFF]))

    def w32(self, addr: int, val: int) -> None:
        assert self.c is not None
        self.c.write(addr, struct.pack("<I", val & 0xFFFFFFFF))

    def ws32(self, addr: int, val: int) -> None:
        assert self.c is not None
        self.c.write(addr, struct.pack("<i", val))

    def wf32(self, addr: int, val: float) -> None:
        assert self.c is not None
        self.c.write(addr, struct.pack("<f", val))

    def wfloats(self, addr: int, vals: list[float]) -> None:
        assert self.c is not None
        self.c.write(addr, struct.pack(f"<{len(vals)}f", *vals))

    def sym(self, name: str) -> int:
        return self.syms[name]

    # -- Controller Input & Tick Synchronization --
    def set_pad(self, buttons: set[str] | list[str] | tuple[str, ...] = (), lx: int = 128, ly: int = 128,
                rx: int = 128, ry: int = 128) -> None:
        assert self.c is not None
        self.c.write(drive.MAILBOX, drive.pad_bytes(set(buttons), rx=rx, ry=ry, lx=lx, ly=ly))

    def release_pad(self) -> None:
        self.set_pad(())

    def race_ticks(self) -> int:
        return self.rs32(G_RACE_TICKS)

    def wait_ticks(self, delta_ticks: int, timeout: float = 30.0) -> int:
        """Wait until `G_RACE_TICKS` advances by at least `delta_ticks` (1200 ticks = 1.0s)."""
        t_start = self.race_ticks()
        target = t_start + delta_ticks
        wall0 = time.time()
        while time.time() - wall0 < timeout:
            cur = self.race_ticks()
            if cur >= target:
                return cur
            rem = target - cur
            # Coarse sleep when far away, tight poll near target for <=1-frame accuracy
            time.sleep(0.015 if rem > 80 else 0.005)
        raise TimeoutError(f"wait_ticks({delta_ticks}) timed out at cur={self.race_ticks()} target={target}")

    def hold_for_ticks(self, buttons: set[str] | list[str] | tuple[str, ...], delta_ticks: int,
                       lx: int = 128, ly: int = 128, release_after: bool = True,
                       sample_every: int = 0) -> list[dict[str, Any]]:
        """Hold buttons/stick for an exact number of race ticks, optionally sampling telemetry."""
        samples: list[dict[str, Any]] = []
        t0 = self.race_ticks()
        target = t0 + delta_ticks
        next_sample = t0 + sample_every if sample_every > 0 else target + 1
        self.set_pad(buttons, lx=lx, ly=ly)
        wall0 = time.time()
        try:
            while time.time() - wall0 < max(20.0, delta_ticks / 400.0 + 10.0):
                cur = self.race_ticks()
                if sample_every > 0 and cur >= next_sample:
                    samples.append(self.read_car_telemetry())
                    next_sample = cur + sample_every
                if cur >= target:
                    break
                time.sleep(0.01)
        finally:
            if release_after:
                self.release_pad()
        cur = self.race_ticks()
        if cur < target:
            # Same contract as wait_ticks: a stalled/hung game must surface as an ERROR (and trigger the
            # session restart in the runner), not as a normal-looking result built from stale telemetry.
            raise TimeoutError(f"hold_for_ticks({delta_ticks}) timed out at cur={cur} target={target}")
        return samples

    def tap(self, btn: str, hold_ticks: int = 80, settle_ticks: int = 80) -> None:
        self.set_pad({btn})
        self.wait_ticks(hold_ticks)
        self.release_pad()
        if settle_ticks > 0:
            self.wait_ticks(settle_ticks)

    def tap_wall(self, btn: str, hold_s: float = 0.12, settle_s: float = 0.25) -> None:
        """Wall-clock tap for Frontend or paused states where G_RACE_TICKS does not advance."""
        self.set_pad({btn})
        time.sleep(hold_s)
        self.release_pad()
        if settle_s > 0:
            time.sleep(settle_s)

    def wait_race_ready(self, timeout: float = 45.0, min_ticks: int = 5400) -> None:
        """Wait until the race is live AND past the 3-2-1-GO countdown (~4800 ticks)."""
        wall0 = time.time()
        while time.time() - wall0 < timeout:
            try:
                gs = self.r8(G_GAME_STATE)
                fe = self.r8(G_IS_FRONTEND)
                car = self.r32(G_P1_CAR_PTR)
                ticks = self.race_ticks()
                if fe == 0 and gs == 4 and 0x00100000 <= car < 0x02000000 and ticks >= min_ticks:
                    phys = self.r32(car + 0xEC)
                    if 0x00100000 <= phys < 0x02000000:
                        body = self.r32(phys + 0x0C)
                        if 0x00100000 <= body < 0x02000000:
                            return
            except Exception:
                pass
            time.sleep(0.15)
        raise TimeoutError(
            f"Race did not become ready within {timeout}s "
            f"(gs={self.r8(G_GAME_STATE)}, fe={self.r8(G_IS_FRONTEND)}, ticks={self.race_ticks()})"
        )

    def wait_reload_complete(self, timeout: float = 45.0, min_ticks: int = 5400) -> None:
        """Wait for an in-place track/car reload to finish (clock resets & 3-2-1-GO finishes)."""
        old_ticks = self.race_ticks()
        wall0 = time.time()
        saw_reset = False
        while time.time() - wall0 < timeout:
            cur = self.race_ticks()
            gs = self.r8(G_GAME_STATE)
            if cur < old_ticks or gs != 4:
                saw_reset = True
            if saw_reset and gs == 4 and cur >= min_ticks and self.r8(G_IS_FRONTEND) == 0:
                car = self.r32(G_P1_CAR_PTR)
                if 0x00100000 <= car < 0x02000000:
                    phys = self.r32(car + 0xEC)
                    if 0x00100000 <= phys < 0x02000000 and 0x00100000 <= self.r32(phys + 0x0C) < 0x02000000:
                        return
            time.sleep(0.15)
        raise TimeoutError("Reload did not complete within timeout")

    # -- Trainer Menu Helpers (100% native EE execution!) --
    def open_menu(self) -> None:
        if self.rs32(self.sym("g_menu_open")) == 0:
            self.tap("SELECT", hold_ticks=60, settle_ticks=60)
        # Verify open (retry once if pad edge missed)
        if self.rs32(self.sym("g_menu_open")) == 0:
            self.tap("SELECT", hold_ticks=80, settle_ticks=80)

    def close_menu(self) -> None:
        if self.rs32(self.sym("g_menu_open")) != 0:
            self.tap("SELECT", hold_ticks=60, settle_ticks=60)
        if self.rs32(self.sym("g_menu_open")) != 0:
            self.tap("SELECT", hold_ticks=80, settle_ticks=80)

    def trainer_exec(self, cursor: int, button: str = "CROSS", close_after: bool = True,
                     set_vars: dict[str, int] | None = None, settle_ticks: int = 80) -> None:
        """Open Trainer Menu, set cursor & optional mod vars, press button so mod runs natively."""
        self.open_menu()
        if set_vars:
            for k, v in set_vars.items():
                self.ws32(self.sym(k), v)
        self.ws32(self.sym("g_cursor"), cursor)
        self.wait_ticks(40)
        self.tap(button, hold_ticks=60, settle_ticks=settle_ticks)
        if close_after and self.rs32(self.sym("g_menu_open")) != 0:
            self.close_menu()

    def clear_all_buffs(self) -> None:
        self.trainer_exec(cursor=6, button="CROSS", close_after=True, settle_ticks=120)

    def teleport_car(self, x: float, y: float, z: float, yaw_deg: float = 0.0, settle_ticks: int = 180) -> None:
        """Teleport P1 cleanly to (x, y, z) facing `yaw_deg` (0 = +Z North, +90 = +X East)
        using the mod's own `teleport_car_to_saved` (syncs body, copy, collision prev_pos, zero vel)."""
        rad = math.radians(yaw_deg)
        c_a = math.cos(rad)
        s_a = math.sin(rad)
        # Row-major 4x4: right=(cos,0,-sin,0), up=(0,1,0,0), fwd=(sin,0,cos,0), pos=(x,y,z,1)
        # Note: teleport_car_to_saved adds +0.65f to Y, so subtract 0.65f here for exact landing Y.
        mtx = [
            c_a,  0.0, -s_a, 0.0,
            0.0,  1.0,  0.0, 0.0,
            s_a,  0.0,  c_a, 0.0,
            x,    y - 0.65, z, 1.0,
        ]
        self.wfloats(self.sym("g_saved_mtx"), mtx)
        self.ws32(self.sym("g_has_saved_pos"), 1)
        self.trainer_exec(cursor=8, button="CROSS", close_after=True, settle_ticks=settle_ticks)

    def reset_to_clean_sandbox(self, x: float = 0.0, y: float = 0.2, z: float = -60.0,
                               yaw_deg: float = 0.0) -> None:
        """Ensure we are on the 1-car Rookie Car-0 Sandbox Arena, clean buffs, and warp P1."""
        need_reload = (
            not self._in_sandbox_arena
            or self._num_cars_cur != 1
            or self._car_id_cur != 0
            or self._car_class_cur != 0
            or self.rs32(self.sym("g_custom_map_active")) != 1
        )
        if need_reload:
            self.reload_sandbox(track_idx=0, num_cars=1, car_id=0, car_class=0)
        self.clear_all_buffs()
        self.teleport_car(x, y, z, yaw_deg=yaw_deg, settle_ticks=200)

    def reload_sandbox(self, track_idx: int = 0, num_cars: int = 1, car_id: int = 0,
                       car_class: int = 0) -> None:
        """Use the Trainer Menu to reload track/car/class/car-count in place."""
        self.open_menu()
        self.ws32(self.sym("g_track_idx"), track_idx)
        self.ws32(self.sym("g_num_cars"), num_cars)
        self.ws32(self.sym("g_car_id"), car_id)
        self.ws32(self.sym("g_car_class"), car_class)
        self.ws32(self.sym("g_cursor"), 2)  # Load Selected Track
        self.wait_ticks(40)
        self.set_pad({"CROSS"})
        time.sleep(0.15)
        self.release_pad()
        self.wait_reload_complete(timeout=45.0, min_ticks=5400)
        self._in_sandbox_arena = (track_idx == 0)
        self._num_cars_cur = num_cars
        self._car_id_cur = car_id
        self._car_class_cur = car_class

    # -- Rich Telemetry Readers --
    def read_car_telemetry(self, car_addr: int | None = None) -> dict[str, Any]:
        car = car_addr if car_addr is not None else self.r32(G_P1_CAR_PTR)
        if not (0x00100000 <= car < 0x02000000):
            return {"valid": False}
        phys = self.r32(car + 0xEC)
        if not (0x00100000 <= phys < 0x02000000):
            return {"valid": False}
        body = self.r32(phys + 0x0C)
        if not (0x00100000 <= body < 0x02000000):
            return {"valid": False}

        pos = self.rfloats(body + 0xD0, 3)
        vel = self.rfloats(body + 0x60, 3)
        angvel = self.rfloats(body + 0x80, 3)
        up = self.rfloats(body + 0xB0, 3)
        fwd = self.rfloats(body + 0xC0, 3)
        speed = self.rf32(body + 0x154)

        wheels_grounded = self.r8(phys + 0x6B0)
        air_time = self.rf32(phys + 0x8EC)
        car9f4 = self.r32(phys + 0x9F4)
        boost_tmr = self.rf32(phys + 0xA38)
        phys_flags = self.r32(phys + 0x1C)

        # Particle emitters on car
        pe970 = self.r32(phys + 0x970)
        pe914 = self.r32(phys + 0x914)
        pe970_cnt = self.rs32(pe970 + 0x178) if 0x00100000 <= pe970 < 0x02000000 else 0
        pe914_cnt = self.rs32(pe914 + 0x178) if 0x00100000 <= pe914 < 0x02000000 else 0

        # Active & held power-ups
        fx_mask = self.r32(car + 0x120)
        held0 = self.rs8(car + 0x134)
        held1 = self.rs8(car + 0x135)
        fx_cnt = min(4, self.r8(car + 0x136))
        active_fx = []
        for i in range(fx_cnt):
            active_fx.append({
                "id": self.rs8(car + 0x138 + i * 8),
                "rem": self.rs32(car + 0x13C + i * 8),
            })

        # Sub-struct (popup for P1, AI stuck counter for AI)
        sub = self.r32(car + 0x158)
        drv_type = self.r8(car + 0xC6)
        stunt_popup = 0
        ai_stuck = 0
        if 0x00100000 <= sub < 0x02000000:
            if drv_type == 1:
                stunt_popup = self.rs32(sub + 0x24)
            else:
                ai_stuck = self.rs8(sub + 0x39)

        return {
            "valid": True,
            "ticks": self.race_ticks(),
            "pos": [round(v, 3) for v in pos],
            "vel": [round(v, 3) for v in vel],
            "angvel": [round(v, 3) for v in angvel],
            "up_y": round(up[1], 3),
            "fwd": [round(v, 3) for v in fwd],
            "speed": round(speed, 3),
            "wheels": wheels_grounded,
            "air_time": round(air_time, 3),
            "car9f4": car9f4,
            "phys_flags": phys_flags,
            "boost_tmr": round(boost_tmr, 3),
            "pe970_cnt": pe970_cnt,
            "pe914_cnt": pe914_cnt,
            "fx_mask": fx_mask,
            "held": [held0, held1],
            "active_fx": active_fx,
            "stunt_popup": stunt_popup,
            "ai_stuck": ai_stuck,
        }

    def read_hud_state(self) -> dict[str, Any]:
        hud_base = self.r32(G_HUD_BASE_PTR)
        if not (0x00100000 <= hud_base < 0x02000000):
            return {"valid": False}
        hud = hud_base + 0x640
        held_ptrs = [self.r32(hud + 0xBB0 + i * 8 + 4) for i in range(2)]
        held_count = sum(1 for p in held_ptrs if 0x00100000 <= p < 0x02000000)

        active = []
        for i in range(4):
            ptr = self.r32(hud + 0xBC0 + i * 8 + 4)
            if 0x00100000 <= ptr < 0x02000000:
                active.append({
                    "slot": i,
                    "state": self.r8(ptr + 0x11F0 + 0x610),
                    "dur": round(self.rf32(ptr + 0x11F0 + 0x614), 2),
                    "fac": round(self.rf32(ptr + 0x11F0 + 0x618), 2),
                    "tmr": round(self.rf32(ptr + 0x11F0 + 0x620), 2),
                    "rep": self.rs32(ptr + 0x11F0 + 0x628),
                })
        hud_c40 = self.r32(hud + 0xC40)
        return {
            "valid": True,
            "held_count": held_count,
            "active_count": hud_c40,
            "hud_c40": hud_c40,
            "active_slots_allocated": len(active),
            "active": active,
        }

    def read_all_cars(self) -> list[dict[str, Any]]:
        n = min(8, self.r32(G_CAR_COUNT_LIVE))
        out = []
        for i in range(n):
            addr = self.r32(G_CAR_ARRAY_LIVE + i * 4)
            t = self.read_car_telemetry(addr)
            t["index"] = i
            t["driver_type"] = self.r8(addr + 0xC6) if 0x00100000 <= addr < 0x02000000 else -1
            out.append(t)
        return out

    def read_actor_summary(self) -> dict[str, Any]:
        """Walk the live actor linked list at 0x001F25F8."""
        cur = self.r32(G_ACTOR_LIST_HEAD)
        total = 0
        by_type: dict[int, int] = {}
        visible = 0
        guard = 0
        while 0x00100000 <= cur < 0x02000000 and guard < 512:
            total += 1
            tp = self.r8(cur + 0xC6)
            by_type[tp] = by_type.get(tp, 0) + 1
            if (self.r32(cur + 0xD4) & 0x20) != 0:
                visible += 1
            cur = self.r32(cur + 0xA0)
            guard += 1
        return {"total": total, "visible": visible, "by_type": {str(k): v for k, v in sorted(by_type.items())}}

    def read_sandbox_pads(self) -> dict[str, Any]:
        """Read live state of all tracked sandbox pickups, hazard mines, and golden eggs."""
        pups = []
        base_p = self.sym("g_fixed_pups")
        for i in range(12):
            a = self.r32(base_p + i * 32)
            respawn = self.rs32(a + 0xEC) if 0x00100000 <= a < 0x02000000 else -1
            pups.append({"id": i, "alive": a != 0, "respawn": respawn})

        hazards = []
        base_h = self.sym("g_hazard_pads")
        for i in range(8):
            a = self.r32(base_h + i * 36)
            did = self.r8(base_h + i * 36 + 0x10)
            cd = self.rs32(base_h + i * 36 + 0x14)
            alive = (0x00100000 <= a < 0x02000000) and self.rs32(a + 0xB0) > 0 and self.rs16(a + 0xC4) >= 0
            hazards.append({"idx": i, "debuff_id": did, "alive": alive, "respawn_cd": cd})

        eggs = []
        base_e = self.sym("g_egg_pads")
        for i in range(6):
            a = self.r32(base_e + i * 20)
            cd = self.rs32(base_e + i * 20 + 0x10)
            alive = (0x00100000 <= a < 0x02000000) and self.rs32(a + 0xB0) > 0 and self.rs16(a + 0xC4) >= 0
            eggs.append({"idx": i, "alive": alive, "respawn_cd": cd})

        return {"pups": pups, "hazards": hazards, "eggs": eggs}

    def capture_shot(self, ctx: TestContext, suffix: str = "") -> str | None:
        if not ctx.take_shots:
            return None
        path = ctx.shot_path(suffix)
        path.parent.mkdir(parents=True, exist_ok=True)
        try:
            drive.shot(str(path))
            if path.exists():
                ctx.shots.append(str(path))
                return str(path)
        except Exception:
            pass
        return None


# ---- A/B Comparison & Reporting ----
def compare_images(path_a: str, path_b: str, box: tuple[float, float, float, float] | None = None,
                   side_by_side_out: Path | None = None) -> dict[str, Any]:
    from PIL import Image, ImageChops

    im_a = Image.open(path_a).convert("RGB")
    im_b = Image.open(path_b).convert("RGB")
    if im_a.size != im_b.size:
        im_b = im_b.resize(im_a.size)

    if side_by_side_out is not None:
        w, h = im_a.size
        canvas = Image.new("RGB", (w * 2, h))
        canvas.paste(im_a, (0, 0))
        canvas.paste(im_b, (w, 0))
        side_by_side_out.parent.mkdir(parents=True, exist_ok=True)
        canvas.save(side_by_side_out)

    crop_a, crop_b = im_a, im_b
    if box is not None:
        w, h = im_a.size
        cbox = (int(w * box[0]), int(h * box[1]), int(w * box[2]), int(h * box[3]))
        crop_a = im_a.crop(cbox)
        crop_b = im_b.crop(cbox)

    diff = ImageChops.difference(crop_a, crop_b)
    hist = diff.histogram()
    # 3 channels x 256 bins
    total_vals = crop_a.size[0] * crop_a.size[1] * 3
    sum_abs = sum((i % 256) * c for i, c in enumerate(hist))
    mad = sum_abs / max(1, total_vals)
    return {"mad": round(mad, 2), "size": list(im_a.size)}


def compare_test_results(test: SandboxTest, res_a: dict[str, Any], res_b: dict[str, Any],
                         diff_dir: Path | None = None) -> dict[str, Any]:
    """Compare one test's metrics & screenshots between orig (A) and full C (B)."""
    if res_a.get("error") or res_b.get("error"):
        return {
            "name": test.name,
            "category": test.category,
            "status": "ERROR",
            "diffs": [f"orig_err={res_a.get('error')}, full_err={res_b.get('error')}"],
            "metrics_a": res_a.get("metrics", {}),
            "metrics_b": res_b.get("metrics", {}),
        }

    ma = res_a.get("metrics", {})
    mb = res_b.get("metrics", {})
    diffs: list[str] = []

    all_keys = sorted(set(ma.keys()) | set(mb.keys()))
    for k in all_keys:
        va, vb = ma.get(k), mb.get(k)
        tol = test.tolerances.get(k)
        if tol is None:
            # Sensible default tolerances if not explicitly configured
            if isinstance(va, bool) or isinstance(vb, bool):
                tol = Tolerance("bool")
            elif isinstance(va, (int, float)) and isinstance(vb, (int, float)):
                tol = Tolerance("abs", 0.5)
            else:
                tol = Tolerance("exact")

        if tol.kind == "info":
            continue
        elif tol.kind == "exact" or tol.kind == "bool":
            if va != vb:
                diffs.append(f"{k}: orig={va!r} vs full={vb!r}")
        elif tol.kind == "set":
            if set(va or []) != set(vb or []):
                diffs.append(f"{k}: orig={sorted(set(va or []))} vs full={sorted(set(vb or []))}")
        elif tol.kind == "abs":
            if va is None or vb is None or abs(float(va) - float(vb)) > tol.value:
                diffs.append(f"{k}: orig={va} vs full={vb} (diff={abs(float(va or 0) - float(vb or 0)):.3f} > {tol.value})")
        elif tol.kind == "rel":
            denom = max(1e-6, abs(float(va or 0)))
            rel = abs(float(va or 0) - float(vb or 0)) / denom
            if rel > tol.value:
                diffs.append(f"{k}: orig={va} vs full={vb} (rel={rel:.3f} > {tol.value})")

    # Baseline validity: the ORIGINAL build must actually have triggered the mechanic under test
    invalid: list[str] = []
    for k in sorted(set(test.expect) | (MECHANIC_FLAGS & set(ma))):
        want = test.expect.get(k, True)
        if k in ma and ma[k] != want:
            invalid.append(f"{k}: orig={ma[k]!r}, expected {want!r} (mechanic did not run on the original build)")

    # Optional visual comparison
    img_info = None
    shots_a = res_a.get("shots", [])
    shots_b = res_b.get("shots", [])
    if shots_a and shots_b:
        sbs = (diff_dir / f"{test.name}_ab.png") if diff_dir else None
        img_info = compare_images(shots_a[-1], shots_b[-1], box=test.screenshot_box, side_by_side_out=sbs)
        if test.max_img_mad is not None and img_info["mad"] > test.max_img_mad:
            diffs.append(f"screenshot_mad: {img_info['mad']} > {test.max_img_mad}")

    return {
        "name": test.name,
        "category": test.category,
        "status": "FAIL" if diffs else ("INVALID" if invalid else "PASS"),
        "diffs": diffs + invalid,
        "img": img_info,
        "metrics_a": ma,
        "metrics_b": mb,
    }


def write_ab_report(out_dir: Path, comparisons: list[dict[str, Any]], meta: dict[str, Any]) -> Path:
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "ab_report.json").write_text(json.dumps({"meta": meta, "results": comparisons}, indent=2))

    passed = sum(1 for c in comparisons if c["status"] == "PASS")
    failed = sum(1 for c in comparisons if c["status"] == "FAIL")
    errored = sum(1 for c in comparisons if c["status"] == "ERROR")
    invalid = sum(1 for c in comparisons if c["status"] == "INVALID")

    lines = [
        "# Rumble Racing Sandbox A/B Test Report",
        "",
        f"- **Original ELF:** `{meta.get('orig_elf')}`",
        f"- **Full-C ELF:** `{meta.get('full_elf')}`",
        f"- **Summary:** **{passed} PASS** / **{failed} FAIL** / **{invalid} INVALID** / **{errored} ERROR** (total {len(comparisons)})",
        "",
        "| Status | Category | Test | Img MAD | Diffs / Notes |",
        "| :--- | :--- | :--- | ---: | :--- |",
    ]
    for c in comparisons:
        mad = f"{c['img']['mad']:.2f}" if c.get("img") else "-"
        note = "; ".join(c["diffs"]) if c["diffs"] else "match"
        lines.append(f"| **{c['status']}** | {c['category']} | `{c['name']}` | {mad} | {note} |")

    md_path = out_dir / "ab_report.md"
    md_path.write_text("\n".join(lines) + "\n")
    return md_path
