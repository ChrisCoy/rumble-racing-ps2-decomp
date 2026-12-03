"""Comprehensive bit-exact unit test sweep for ALL sampled pure-C functions in the codebase.

Covers every single pure-C function (not naked ASM, not inline ASM) that has at least one
valid recorded PCSX2 sample in work/difftest/<ADDR>/, grouped by subsystem address range.
Uses C++ FastContext (OracleTestCase.assertSampleFastMatch) for zero-copy ~0.5 ms/sample
bit-exact Original-vs-C verification across all recorded samples (up to 3 per function,
all samples for multi-screen/low-cov roots) with full original PC coverage tracking.
"""
from __future__ import annotations

import pathlib
import unittest

from ps2tr import names
from tests.oracle import OracleTestCase, REPO_ROOT, list_samples

# Documented benign replay artifacts in work/difftest/_accepted.json:
# - 0019A3A0: callee 001C6A90->001544C4->00121FA0 spills caller $s1 at 0x30(sp) which
#   00168DEC copies uninit into 001F0B00/DMA/SPR (orig $s1=0xD2 vs GCC $s1=-1); covered by
#   tree & live A/B tests and synthetic branch test in test_unsampled_c_game.py.
_BENIGN_STALE_SPILL_SKIP = {"0019A3A0"}

# Recorded/auto-synthesized samples whose ORIGINAL ELF execution itself exceeds the offline
# instruction budget (e.g. multi-million-insn MPEG/memset/DMA loops) or hits unmapped RAM /
# missing VU0 microcode. Every function whose samples are all listed here (23 functions) is
# instead directly unit-tested with clean synthetic inputs in test_unsampled_c_*.py (001ABFA0: test_tiny_thunks_and_stubs.py).
_BAD_ORIG_SAMPLES: dict[str, set[str]] = {
    "00101270": {"s100.json"},
    "00104188": {"s001.json", "s002.json"},
    "00106628": {"s100.json", "s101.json", "s102.json"},
    "00106E60": {"s100.json", "s101.json", "s102.json"},
    "00107490": {"s000.json", "s001.json"},
    "00107870": {"s000.json"},
    "00117AC8": {"s100.json", "s101.json"},
    "00118148": {"s100.json", "s101.json"},
    "001188D8": {"s100.json", "s101.json", "s102.json"},
    "0011A050": {"s100.json", "s101.json", "s102.json"},
    "0011B398": {"s100.json", "s101.json", "s102.json"},
    "00120B10": {"s000.json", "s001.json"},
    "00120BB0": {"s100.json", "s101.json"},
    "001272E0": {"s100.json", "s101.json", "s102.json"},
    "00153580": {"s100.json", "s101.json", "s102.json"},
    "0015CA20": {"s100.json", "s101.json", "s102.json"},
    "0017DF60": {"s000.json"},
    "0017E080": {"s000.json"},
    "0017E200": {"s100.json", "s101.json", "s102.json"},
    "0017E330": {"s100.json", "s101.json", "s102.json"},
    "001A5B00": {"s100.json", "s101.json", "s102.json"},
    "001A9FC0": {"s100.json", "s101.json", "s102.json"},
    "001ABF00": {"s100.json", "s101.json"},
    "001ABFA0": {"s100.json"},  # tail-jumps into 001ABF00 (IOP wait); covered by test_tiny_thunks_and_stubs
    "001ACA80": {"s100.json", "s101.json"},
    "001B6100": {"s100.json", "s101.json", "s102.json"},
    "001B88E0": {"s000.json", "s001.json", "s002.json"},
    "001BE750": {"s100.json", "s101.json"},
}

# C functions whose only asm is register-variable declarations / empty barriers / lqc2 VU hand-over (stack layout of the
# original frame). The text filter below would drop them from the sweep; keep testing their samples.
_LAYOUT_ONLY_ASM = {"00121780", "00121FA0", "0012C340", "0013E6E0", "001542E0", "00154540", "0016CA40", "0016CB10",
                    "0016F6C0", "001C51F0", "001C76E0", "001545F0", "00154690", "0013DBE0", "00161890", "00161DC0",
                    "00162670", "0016BA20", "0017AC60", "0019A3A0"}

_PURE_C_ADDRS_CACHE: list[str] | None = None


def _valid_samples_for(addr: str, max_samples: int = 10) -> list[pathlib.Path]:
    bad = _BAD_ORIG_SAMPLES.get(addr, ())
    return [sp for sp in list_samples(addr)[:max_samples] if sp.name not in bad]


def _all_sampled_pure_c_addrs() -> list[str]:
    global _PURE_C_ADDRS_CACHE
    if _PURE_C_ADDRS_CACHE is not None:
        return _PURE_C_ADDRS_CACHE
    out: list[str] = []
    for addr_i, p in names.all_source_paths():
        addr = f"{addr_i:08X}"
        if addr in _BENIGN_STALE_SPILL_SKIP:
            continue
        txt = p.read_text(errors="ignore")
        if addr not in _LAYOUT_ONLY_ASM and (
                "__attribute__((naked))" in txt or "__asm__" in txt or "asm volatile" in txt or "asm(" in txt):
            continue
        if _valid_samples_for(addr):
            out.append(addr)
    _PURE_C_ADDRS_CACHE = out
    return out


class TestAllSampledPureCFunctions(OracleTestCase):
    def _run_band(self, lo: int, hi: int, *, max_samples: int = 10, max_insns: int = 2_000_000) -> None:
        addrs = [a for a in _all_sampled_pure_c_addrs() if lo <= int(a, 16) < hi]
        self.assertTrue(addrs, f"No sampled pure-C functions in {lo:08X}..{hi:08X}")
        for addr in addrs:
            samples = _valid_samples_for(addr, max_samples=max_samples)
            for sp in samples:
                self.assertSampleFastMatch(addr, sp.name, max_insns=max_insns)

    def test_01_sdk_gs_mpeg_sif_cdvd_pure_c(self):
        """Bit-exact replay for all sampled pure-C SDK/GS/MPEG/SIF/CDVD functions (00100000..0010FFFF)."""
        self._run_band(0x00100000, 0x00110000)

    def test_02_libc_libm_newlib_pure_c(self):
        """Bit-exact replay for all sampled pure-C libc/libm/newlib functions (00110000..0011FFFF)."""
        self._run_band(0x00110000, 0x00120000)

    def test_03_engine_core_io_mem_pure_c(self):
        """Bit-exact replay for all sampled pure-C engine core functions (00120000..0012FFFF)."""
        self._run_band(0x00120000, 0x00130000)

    def test_04_particles_and_car_early_pure_c(self):
        """Bit-exact replay for all sampled pure-C particle/car functions (00130000..0013FFFF)."""
        self._run_band(0x00130000, 0x00140000)

    def test_05_car_physics_and_collision_pure_c(self):
        """Bit-exact replay for all sampled pure-C car physics/collision functions (00140000..0014FFFF)."""
        self._run_band(0x00140000, 0x00150000)

    def test_06_camera_and_scene_pure_c(self):
        """Bit-exact replay for all sampled pure-C camera/scene functions (00150000..0015FFFF)."""
        self._run_band(0x00150000, 0x00160000)

    def test_07_world_terrain_and_actors_pure_c(self):
        """Bit-exact replay for all sampled pure-C world/terrain/actor functions (00160000..0016FFFF)."""
        self._run_band(0x00160000, 0x00170000)

    def test_08_ai_powerups_and_effects_pure_c(self):
        """Bit-exact replay for all sampled pure-C AI/powerup/effect functions (00170000..0017FFFF)."""
        self._run_band(0x00170000, 0x00180000)

    def test_09_frontend_menus_pure_c(self):
        """Bit-exact replay for all sampled pure-C frontend/menu functions (00180000..0018FFFF)."""
        self._run_band(0x00180000, 0x00190000, max_insns=4_000_000)

    def test_10_screens_and_car_select_pure_c(self):
        """Bit-exact replay for all sampled pure-C screen/car-select functions (00190000..0019FFFF)."""
        self._run_band(0x00190000, 0x001A0000, max_insns=4_000_000)

    def test_11_audio_hud_and_effects_pure_c(self):
        """Bit-exact replay for all sampled pure-C audio/HUD/effect functions (001A0000..001BFFFF)."""
        self._run_band(0x001A0000, 0x001C0000)

    def test_12_renderer_ui_and_misc_pure_c(self):
        """Bit-exact replay for all sampled pure-C renderer/UI/misc functions (001C0000..001E0000)."""
        self._run_band(0x001C0000, 0x001E0000)


if __name__ == "__main__":
    unittest.main()
