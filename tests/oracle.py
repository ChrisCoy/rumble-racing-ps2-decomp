"""Bit-exact R5900/VU0/IPU offline test oracle for Rumble Racing (SLUS_201.74).

Runs the original MIPS ELF (SLUS_201.74) side-by-side with the compiled C candidate
(`work/<ADDR>/candidate.c`) or full compiled C tree (`work/tree/img`) using the C++
fast R5900 interpreter (`ps2tr/r5900_fast.dll` via `difftest.py`).

Design goals:
- Zero PCSX2 required: executes thousands of unit & edge-case tests in seconds.
- Bit-exact oracle: verifies v0/f0, callee-saved GPR/FPR, every written RAM/SPR byte,
  VU0 data memory, ordered I/O writes, EE syscalls, IPU/DMA state, and canary guards.
- Anti-vacuity: `must_reach` asserts that the original function actually executed the
  targeted branch PCs (a test can never silently pass via an early exit).
- Coverage tracking: accumulates executed original PCs per function across the run.
"""
from __future__ import annotations

import bisect
import json
import math
import os
import struct
import subprocess
import sys
import unittest
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Callable

REPO_ROOT = Path(__file__).resolve().parents[1]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from tools import difftest as dt  # noqa: E402
from elftools.elf.elffile import ELFFile  # noqa: E402
from ps2tr import binary, compiler, load_config, names  # noqa: E402
from ps2tr.r5900 import M32, M64, Memory, sx32  # noqa: E402

GP_BASE = dt.GP_BASE
ARENA_BASE = 0x01C00000
ARENA_LIMIT = 0x01DF0000
DEFAULT_SP = 0x01FF8000
CANARY_BYTE = 0xA5

# Global coverage accumulator: addr_hex -> set of executed original PCs inside [f.start, f.end)
COVERAGE_TRACKER: dict[str, set[int]] = defaultdict(set)
CASE_COUNTER: dict[str, int] = defaultdict(int)

# ---- Float / Vector / Matrix helpers ----

def f32_bits(x: float) -> int:
    return struct.unpack("<I", struct.pack("<f", x))[0]


def bits_f32(u: int) -> float:
    return struct.unpack("<f", struct.pack("<I", u & M32))[0]


def f64_bits(x: float) -> int:
    return struct.unpack("<Q", struct.pack("<d", x))[0]


def bits_f64(u: int) -> float:
    return struct.unpack("<d", struct.pack("<Q", u & M64))[0]


def pack_vec4(x: float, y: float, z: float, w: float = 1.0) -> bytes:
    return struct.pack("<4f", x, y, z, w)


def pack_vec4_bits(x: int, y: int, z: int, w: int) -> bytes:
    return struct.pack("<4I", x & M32, y & M32, z & M32, w & M32)


def unpack_vec4(raw: bytes) -> tuple[float, float, float, float]:
    return struct.unpack("<4f", raw[:16])


def pack_mat4(rows: list[tuple[float, float, float, float]]) -> bytes:
    assert len(rows) == 4
    return b"".join(struct.pack("<4f", *r) for r in rows)


def identity_mat4() -> bytes:
    return pack_mat4([
        (1.0, 0.0, 0.0, 0.0),
        (0.0, 1.0, 0.0, 0.0),
        (0.0, 0.0, 1.0, 0.0),
        (0.0, 0.0, 0.0, 1.0),
    ])


# ---- Cached static ELF RAM, VU0 microcode, samples, and compiled C builds ----

_ELF_BASE_RAM: bytes | None = None
_DEFAULT_VU0_MICRO: bytes | None = None
_DEFAULT_VU0_DATA: bytes | None = None
_BUILD_CACHE: dict[tuple[str, str, str], tuple[dict, int, str]] = {}
_SAMPLE_CACHE: dict[str, dict] = {}
_TREE_META_CACHE: dict[bool, dict] = {}
_SAVESTATE_CACHE: dict[str, dict] = {}


def elf_base_ram() -> bytes:
    """32 MB RAM image preloaded with all PT_LOAD segments from the original SLUS_201.74 ELF."""
    global _ELF_BASE_RAM
    if _ELF_BASE_RAM is None:
        cfg = load_config()
        elf_path = Path(cfg["inputs"]["elf"])
        buf = bytearray(dt.RAM_HI)
        with elf_path.open("rb") as f:
            ef = ELFFile(f)
            for seg in ef.iter_segments():
                if seg.header.p_type == "PT_LOAD":
                    va = seg.header.p_vaddr
                    data = seg.data()
                    end = min(dt.RAM_HI, va + len(data))
                    if va < dt.RAM_HI:
                        buf[va:end] = data[:end - va]
        _ELF_BASE_RAM = bytes(buf)
    return _ELF_BASE_RAM


def default_vu0_mem() -> tuple[bytes, bytes]:
    """Authentic game VU0 microcode (4 KB) and data memory (4 KB) captured from a live race."""
    global _DEFAULT_VU0_MICRO, _DEFAULT_VU0_DATA
    if _DEFAULT_VU0_MICRO is None:
        ss_dir = REPO_ROOT / "work" / "_ss"
        mic_p = ss_dir / "c01_vu0MicroMem.bin"
        dat_p = ss_dir / "c01_vu0Memory.bin"
        if mic_p.exists() and dat_p.exists():
            _DEFAULT_VU0_MICRO = mic_p.read_bytes()[:0x1000].ljust(0x1000, b"\0")
            _DEFAULT_VU0_DATA = dat_p.read_bytes()[:0x1000].ljust(0x1000, b"\0")
        else:
            # Fallback to a race sample with VU0 microcode
            for candidate in ("001424C0", "001489D0", "001542E0"):
                sp = dt.DT / candidate / "s000.json"
                if sp.exists():
                    st = json.loads(sp.read_text())
                    if st.get("vu0_micro"):
                        _DEFAULT_VU0_MICRO = bytes.fromhex(st["vu0_micro"]).ljust(0x1000, b"\0")
                        _DEFAULT_VU0_DATA = bytes.fromhex(st.get("vu0_data", "")).ljust(0x1000, b"\0")
                        break
            if _DEFAULT_VU0_MICRO is None:
                _DEFAULT_VU0_MICRO = bytes(0x1000)
                _DEFAULT_VU0_DATA = bytes(0x1000)
    return _DEFAULT_VU0_MICRO, _DEFAULT_VU0_DATA


def _return_kind_fixed(src: Path, addr: str) -> str:
    """Fix difftest.return_kind for single-line `__attribute__((naked)) void func_...` definitions."""
    import re
    text = dt.names.read_canonical(src)  # sources may use readable names; the definition is searched as func_<ADDR>
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    text = re.sub(r"__attribute__\s*\(\([^)]*\)\)", " ", text)
    m = re.search(r"(?:^|[;}\n])([^;{}()#]*?)\bfunc_" + addr + r"\s*\([^;{]*\)\s*\{", text, re.I)
    if not m:
        return dt.return_kind(src, addr)
    head = m.group(1).splitlines()[-1] if m.group(1).strip() else ""
    t = re.sub(r"\b(static|inline|extern|const|volatile)\b", " ", head).strip()
    if "*" in t:
        return "int"
    if re.search(r"\bvoid$", t):
        return "void"
    if re.search(r"\b(f32|float)$", t):
        return "float"
    if re.search(r"\b(u64|s64|long long)$", t):
        return "int64"
    return "int"


def get_compiled_c(addr: str, src: Path | None = None, opt: str | None = None) -> tuple[dict, int, str]:
    """Compile (or fetch cached) C source for `addr`. Returns (segs, entry, ret_kind)."""
    addr = addr.upper()
    src_p = Path(src) if src else names.source_path(addr)
    opt_s = opt or dt._best_opt(addr)
    key = (addr, str(src_p.resolve()), opt_s)
    cached = _BUILD_CACHE.get(key)
    if cached is not None:
        return cached
    segs, entry = dt.build_c(addr, src_p, opt_s)
    rk = _return_kind_fixed(src_p, addr)
    _BUILD_CACHE[key] = (segs, entry, rk)
    return segs, entry, rk


def load_recorded_sample(addr: str, name: str = "s000.json") -> dict:
    """Load a recorded difftest sample, caching only its compact sparse pages (~20 KB, not 32 MB)."""
    addr = addr.upper()
    p = dt.DT / addr / name
    key = str(p.resolve())
    cached = _SAMPLE_CACHE.get(key)
    if cached is None:
        if not p.exists():
            raise FileNotFoundError(f"Sample not found: {p}")
        st_raw, raw_ram, spr_b = dt._load_sample_sparse(p)
        cached = (st_raw, raw_ram, spr_b)
        # Keep cache bounded so multi-hundred-function runs stay under ~64 MB RAM
        if len(_SAMPLE_CACHE) >= 256:
            _SAMPLE_CACHE.clear()
        _SAMPLE_CACHE[key] = cached
    st_raw, raw_ram, spr_b = cached
    out = dict(st_raw)
    if "page_list" in st_raw:
        ram = bytearray(dt.RAM_HI)
        base_va, blob, tpages = dt._text_blob()
        ram[base_va:base_va + len(blob)] = blob
        for i, pg in enumerate(st_raw["page_list"]):
            ram[pg << 12:(pg + 1) << 12] = raw_ram[i << 12:(i + 1) << 12]
        out["ram"] = ram
        out["present"] = set(tpages) | set(st_raw["page_list"])
    else:
        out["ram"] = bytearray(raw_ram)
        out["present"] = None
    out["spr"] = bytearray(spr_b)
    out["gpr"] = list(st_raw["gpr"])
    out["fpr"] = list(st_raw["fpr"])
    if st_raw.get("vu0f") is not None:
        out["vu0f"] = list(st_raw["vu0f"])
    if st_raw.get("vu0i") is not None:
        out["vu0i"] = list(st_raw["vu0i"])
    return out


def list_samples(addr: str, glob: str = "s*.json", *, skip_orig_err: bool = True) -> list[Path]:
    d = dt.DT / addr.upper()
    if not d.exists():
        return []
    out: list[Path] = []
    for p in sorted(d.glob(glob)):
        if skip_orig_err:
            try:
                if json.loads(p.read_text()).get("orig_err"):
                    continue
            except Exception:
                continue
        out.append(p)
    return out


# ---- Arena allocator & Test Case builder ----

class TestCase:
    """Mutable machine state for a single bit-exact Original-vs-C unit test."""

    def __init__(self, st: dict, arena_base: int = ARENA_BASE):
        self.st = st
        self._ptr = arena_base
        self._canaries: list[tuple[int, bytes]] = []
        self._io_init: dict[int, int] = {}

    @classmethod
    def synthetic(cls, *, load_vu0: bool = True, sp: int = DEFAULT_SP) -> "TestCase":
        """Create a clean machine state preloaded with the original ELF and optional VU0 microcode."""
        ram = bytearray(elf_base_ram())
        spr = bytearray(0x4000)
        gpr = [0] * 35
        gpr[28] = GP_BASE
        gpr[29] = sp
        # Put recognizable non-zero values in callee-saved registers so clobbers are caught
        for i, r in enumerate(range(16, 24)):
            gpr[r] = 0x11110000 + i * 0x101
        gpr[30] = 0x111100EE
        fpr = [0] * 32
        for i, r in enumerate(range(20, 31)):
            fpr[r] = f32_bits(float(i + 1) * 1.25)
        st: dict[str, Any] = {
            "ram": ram,
            "spr": spr,
            "present": None,
            "gpr": gpr,
            "fpr": fpr,
            "fcr": [0] * 32,
            "vu0f": [0] * 33,
            "vu0i": [0] * 32,
        }
        st["vu0f"][0] = 0x3F800000 << 96
        if load_vu0:
            mic, dat = default_vu0_mem()
            st["vu0_micro"] = mic.hex()
            st["vu0_data"] = dat.hex()
        return cls(st)

    @classmethod
    def from_sample(cls, addr: str, sample: str = "s000.json", *, ensure_vu0: bool = False) -> "TestCase":
        """Clone a recorded difftest sample for targeted edge-case mutation."""
        st = load_recorded_sample(addr, sample)
        tc = cls(st)
        if ensure_vu0:
            tc.ensure_vu0()
        return tc

    def ensure_vu0(self) -> None:
        """Load the game's default VU0 microcode if this sample didn't capture non-zero VU0 micro-memory."""
        mic_hex = self.st.get("vu0_micro")
        if not mic_hex or not any(ch != "0" for ch in mic_hex):
            d_mic, d_dat = default_vu0_mem()
            self.st["vu0_micro"] = d_mic.hex()
            if not self.st.get("vu0_data"):
                self.st["vu0_data"] = d_dat.hex()

    # -- Arena allocation with optional guard canaries --
    def alloc(self, size: int, *, align: int = 16, offset: int = 0, fill: int = 0, guard: int = 0) -> int:
        """Allocate `size` bytes from test arena; optional pre/post guard canaries."""
        if guard > 0:
            self._ptr = (self._ptr + 15) & ~15
            pre = self._ptr
            pre_bytes = bytes([CANARY_BYTE]) * guard
            self.write_bytes(pre, pre_bytes)
            self._canaries.append((pre, pre_bytes))
            self._ptr += guard
        if align > 1:
            self._ptr = (self._ptr + align - 1) & ~(align - 1)
        addr = self._ptr + offset
        end = addr + size
        if end + guard > ARENA_LIMIT:
            raise MemoryError("TestCase arena exhausted")
        self.write_bytes(addr, bytes([fill & 0xFF]) * size)
        self._ptr = end
        if guard > 0:
            post = self._ptr
            post_bytes = bytes([CANARY_BYTE]) * guard
            self.write_bytes(post, post_bytes)
            self._canaries.append((post, post_bytes))
            self._ptr += guard
        return addr

    def alloc_bytes(self, data: bytes, *, align: int = 16, offset: int = 0, guard: int = 0) -> int:
        addr = self.alloc(len(data), align=align, offset=offset, guard=guard)
        self.write_bytes(addr, data)
        return addr

    def alloc_cstr(self, s: bytes, *, align: int = 16, offset: int = 0, pad_to: int = 0, guard: int = 0) -> int:
        data = s if s.endswith(b"\0") else (s + b"\0")
        if pad_to > len(data):
            data = data + bytes(pad_to - len(data))
        return self.alloc_bytes(data, align=align, offset=offset, guard=guard)

    def alloc_vec4(self, x: float, y: float, z: float, w: float = 1.0, *, guard: int = 16) -> int:
        return self.alloc_bytes(pack_vec4(x, y, z, w), align=16, guard=guard)

    def alloc_mat4(self, rows: list[tuple[float, float, float, float]], *, guard: int = 16) -> int:
        return self.alloc_bytes(pack_mat4(rows), align=16, guard=guard)

    # -- Memory read/write helpers --
    def _ensure_pages(self, addr: int, n: int) -> None:
        pres = self.st.get("present")
        if pres is not None and addr < dt.RAM_HI:
            for pg in range(addr >> 12, ((addr + max(1, n) - 1) >> 12) + 1):
                pres.add(pg)

    def write_bytes(self, addr: int, data: bytes) -> None:
        if 0x70000000 <= addr < 0x70004000:
            off = addr - 0x70000000
            self.st["spr"][off:off + len(data)] = data
        else:
            a = addr & 0x0FFFFFFF
            self._ensure_pages(a, len(data))
            self.st["ram"][a:a + len(data)] = data

    def write_u8(self, addr: int, v: int) -> None:
        self.write_bytes(addr, struct.pack("<B", v & 0xFF))

    def write_s8(self, addr: int, v: int) -> None:
        self.write_bytes(addr, struct.pack("<b", v))

    def write_u16(self, addr: int, v: int) -> None:
        self.write_bytes(addr, struct.pack("<H", v & 0xFFFF))

    def write_s16(self, addr: int, v: int) -> None:
        self.write_bytes(addr, struct.pack("<h", v))

    def write_u32(self, addr: int, v: int) -> None:
        self.write_bytes(addr, struct.pack("<I", v & M32))

    def write_s32(self, addr: int, v: int) -> None:
        self.write_bytes(addr, struct.pack("<i", v))

    def write_u64(self, addr: int, v: int) -> None:
        self.write_bytes(addr, struct.pack("<Q", v & M64))

    def write_f32(self, addr: int, v: float) -> None:
        self.write_bytes(addr, struct.pack("<f", v))

    def write_f64(self, addr: int, v: float) -> None:
        self.write_bytes(addr, struct.pack("<d", v))

    def read_u8(self, addr: int) -> int:
        if 0x70000000 <= addr < 0x70004000:
            return self.st["spr"][addr - 0x70000000]
        return self.st["ram"][addr & 0x0FFFFFFF]

    def read_u32(self, addr: int) -> int:
        if 0x70000000 <= addr < 0x70004000:
            return struct.unpack_from("<I", self.st["spr"], addr - 0x70000000)[0]
        return struct.unpack_from("<I", self.st["ram"], addr & 0x0FFFFFFF)[0]

    def read_s32(self, addr: int) -> int:
        if 0x70000000 <= addr < 0x70004000:
            return struct.unpack_from("<i", self.st["spr"], addr - 0x70000000)[0]
        return struct.unpack_from("<i", self.st["ram"], addr & 0x0FFFFFFF)[0]

    def read_f32(self, addr: int) -> float:
        if 0x70000000 <= addr < 0x70004000:
            return struct.unpack_from("<f", self.st["spr"], addr - 0x70000000)[0]
        return struct.unpack_from("<f", self.st["ram"], addr & 0x0FFFFFFF)[0]

    # -- Register helpers --
    def set_reg(self, r: int, val: int, *, raw128: bool = False) -> None:
        if raw128:
            self.st["gpr"][r] = val & ((1 << 128) - 1)
        elif -0x80000000 <= val <= 0xFFFFFFFF:
            self.st["gpr"][r] = sx32(val) & M64
        else:
            self.st["gpr"][r] = val & M64

    def set_reg64(self, r: int, val: int) -> None:
        self.st["gpr"][r] = val & M64

    def set_reg128(self, r: int, lo64: int, hi64: int) -> None:
        self.st["gpr"][r] = (lo64 & M64) | ((hi64 & M64) << 64)

    def set_args(self, *args: int) -> None:
        """Set EABI integer/pointer argument registers $a0-$a3 ($4-$7), $t0-$t3 ($8-$11)."""
        for i, v in enumerate(args):
            if i >= 8:
                raise ValueError("Use set_stack_arg for args beyond the 8 EABI int registers")
            self.set_reg(4 + i, v)

    def set_args64(self, *args: int) -> None:
        """Set 64-bit integer argument registers without 32-bit sign-extension."""
        for i, v in enumerate(args):
            if i >= 8:
                raise ValueError("Max 8 int registers")
            self.set_reg64(4 + i, v)

    def set_fargs(self, *args: float) -> None:
        """Set EABI float argument registers $f12-$f19."""
        for i, v in enumerate(args):
            if i >= 8:
                raise ValueError("Max 8 float registers ($f12-$f19)")
            self.st["fpr"][12 + i] = f32_bits(v)

    def set_fargs_bits(self, *bits: int) -> None:
        """Set EABI float argument registers $f12-$f19 by exact u32 bit pattern."""
        for i, b in enumerate(bits):
            if i >= 8:
                raise ValueError("Max 8 float registers ($f12-$f19)")
            self.st["fpr"][12 + i] = b & M32

    def set_stack_arg(self, sp_offset: int, val: int, width: int = 4) -> None:
        """Write an argument onto the caller's stack at $sp + sp_offset."""
        sp = self.st["gpr"][29] & M32
        if width == 4:
            self.write_u32(sp + sp_offset, val)
        elif width == 8:
            self.write_u64(sp + sp_offset, val)
        else:
            raise ValueError(f"Unsupported width {width}")

    def set_vf(self, idx: int, x: float, y: float, z: float, w: float) -> None:
        if "vu0f" not in self.st or len(self.st["vu0f"]) < 33:
            self.st["vu0f"] = [0] * 33
            self.st["vu0f"][0] = 0x3F800000 << 96
        val = (
            f32_bits(x)
            | (f32_bits(y) << 32)
            | (f32_bits(z) << 64)
            | (f32_bits(w) << 96)
        )
        self.st["vu0f"][idx] = val

    def set_io(self, addr: int, val: int) -> None:
        self._io_init[addr & M32] = val


@dataclass
class OracleResult:
    addr: str
    mo: Any
    memo: Any
    mc: Any
    memc: Any
    orig_pcs: set[int]
    diffs: list[str]
    orig_icount: int
    c_icount: int

    @property
    def v0_32(self) -> int:
        return self.mo.r(2) & M32

    @property
    def v0_s32(self) -> int:
        v = self.mo.r(2) & M32
        return v - 0x100000000 if v & 0x80000000 else v

    @property
    def v0_64(self) -> int:
        return self.mo.r(2) & M64

    @property
    def f0_bits(self) -> int:
        return self.mo.fpr[0] & M32

    @property
    def f0(self) -> float:
        return bits_f32(self.mo.fpr[0])

    def read_bytes(self, addr: int, n: int, side: str = "orig") -> bytes:
        mem = self.memo if side == "orig" else self.memc
        return bytes(mem.byte_at(addr + i) for i in range(n))

    def read_u32(self, addr: int, side: str = "orig") -> int:
        return struct.unpack("<I", self.read_bytes(addr, 4, side))[0]

    def read_s32(self, addr: int, side: str = "orig") -> int:
        return struct.unpack("<i", self.read_bytes(addr, 4, side))[0]

    def read_u64(self, addr: int, side: str = "orig") -> int:
        return struct.unpack("<Q", self.read_bytes(addr, 8, side))[0]

    def read_f32(self, addr: int, side: str = "orig") -> float:
        return struct.unpack("<f", self.read_bytes(addr, 4, side))[0]

    def read_vec4(self, addr: int, side: str = "orig") -> tuple[float, float, float, float]:
        return struct.unpack("<4f", self.read_bytes(addr, 16, side))


def _run_with_io(st: dict, entry: int, segs: dict | None, max_insns: int, io_init: dict[int, int], trace=None):
    mem = Memory(
        bytearray(st["ram"]),
        bytearray(st["spr"]),
        present=set(st["present"]) if st.get("present") is not None else None,
    )
    if io_init:
        mem.io.update(io_init)
    if segs:
        for va, data in segs.items():
            mem.add_region(va, data)
    dt.attach_hw(mem, st)
    m = dt._setup(st, mem)
    m.trace = trace
    sp0 = m.gpr[29] & M32
    err = None
    try:
        m.call(entry, max_insns)
    except Exception as e:
        err = f"{type(e).__name__}: {e}"
    return m, mem, sp0, err


def run_oracle(
    addr: str,
    case: TestCase,
    *,
    ret_kind: str | None = None,
    check_v0_even_if_void: bool = False,
    max_insns: int = 500_000,
    src: Path | None = None,
    opt: str | None = None,
    allow_reloc_ptrs: bool = False,
    check_canaries: bool = True,
) -> OracleResult:
    """Execute Original ELF vs compiled C candidate on `case` and return detailed comparison."""
    addr = addr.upper()
    orig_addr = int(addr, 16)
    segs, entry, auto_ret = get_compiled_c(addr, src=src, opt=opt)
    rk = ret_kind or auto_ret
    if check_v0_even_if_void and rk == "void":
        rk = "int"

    orig_pcs: set[int] = set()
    mo, memo, sp0, eo = _run_with_io(case.st, orig_addr, None, max_insns, case._io_init, trace=orig_pcs)
    if eo:
        raise AssertionError(f"{addr}: original ELF failed to execute case: {eo} (icount={mo.icount})")

    # Record coverage inside function bounds
    f_lo, f_hi = dt._func_bounds(orig_addr)
    COVERAGE_TRACKER[addr].update(pc for pc in orig_pcs if f_lo <= pc < f_hi)
    CASE_COUNTER[addr] += 1

    mc, memc, _, ec = _run_with_io(case.st, entry, segs, max_insns, case._io_init)
    if ec:
        return OracleResult(addr, mo, memo, mc, memc, orig_pcs, [f"C run error: {ec} (orig ran {mo.icount} insns)"], mo.icount, mc.icount)

    if allow_reloc_ptrs:
        lo, hi = dt._text_range()
        words = {k & ~3 for k in (memo.written | memc.written)}
        for w in words:
            if w >= dt.RAM_HI:
                continue
            ov = int.from_bytes(bytes(memo.byte_at(w + i) for i in range(4)), "little")
            cv = int.from_bytes(bytes(memc.byte_at(w + i) for i in range(4)), "little")
            if ov != cv and dt.CODE_BASE <= cv < dt.CODE_BASE + 0x01000000 and lo <= ov < hi:
                memc.ram[w:w + 4] = ov.to_bytes(4, "little")

    diffs = dt.compare((mo, memo), (mc, memc), sp0, rk)

    # Check stray RAM pages
    stray = sorted(pg for pg in memc.missing - memo.missing if not ((sp0 - 0x10000) >> 12 <= pg <= sp0 >> 12))
    if stray:
        diffs.append("C touched RAM original never touched: " + ", ".join(f"{pg << 12:08X}" for pg in stray[:8]))

    # Check guard canaries on BOTH sides (catch any C overflow even if orig didn't write there)
    if check_canaries and case._canaries:
        for caddr, expected in case._canaries:
            got_c = bytes(memc.byte_at(caddr + i) for i in range(len(expected)))
            got_o = bytes(memo.byte_at(caddr + i) for i in range(len(expected)))
            if got_c != got_o:
                diffs.append(f"Canary mismatch @{caddr:08X}+{len(expected)}: orig={got_o.hex()} c={got_c.hex()}")

    return OracleResult(addr, mo, memo, mc, memc, orig_pcs, diffs, mo.icount, mc.icount)


# ---- Whole-C-build Tree Integration Helper ----

def get_tree_meta(*, rebuild: bool = False) -> dict:
    """Load (and incrementally rebuild if stale) the full 2172-function tree image."""
    if not rebuild and False in _TREE_META_CACHE:
        return _TREE_META_CACHE[False]
    ns = type("Args", (), {"only_file": "", "rebuild": rebuild})()
    meta = dt._tree_image(ns)
    _TREE_META_CACHE[False] = meta
    return meta


def run_tree_sample(
    addr: str,
    sample: str = "s000.json",
    *,
    max_insns: int = 5_000_000,
    ignore_v0: bool = False,
    mutate_fn: Callable[[dict], None] | None = None,
    revert: set[str] | None = None,
) -> tuple[list[str], int, int, int]:
    """Run whole-C build (`work/tree/img`) vs original ELF on a sample of `addr`.
    Returns (diffs, orig_icount, c_icount, orig_calls)."""
    addr = addr.upper()
    meta = get_tree_meta()
    entries = dt._tree_entries(meta)
    namer = dt._Namer(meta)
    st = dt._with_text(load_recorded_sample(addr, sample))
    if mutate_fn is not None:
        mutate_fn(st)
    ns = type("Args", (), {"max_insns": max_insns, "ignore": ""})()
    rev = {x.upper() for x in (revert or set())}
    # If the recorded sample has drive.py's scePadRead mailbox stub patched at 0x0010EBF0,
    # keep 0010EBF0 on the sample's patched stub so both sides read the identical recorded pad input.
    if st["ram"][0x0010EBF0:0x0010EBF8] != elf_base_ram()[0x0010EBF0:0x0010EBF8]:
        rev.add("0010EBF0")
    ro = dt._tree_run(st, int(addr, 16), None, set(), entries, max_insns)
    if ro[4]:
        raise AssertionError(f"tree {addr}/{sample}: original run failed: {ro[4]}")
    rc = dt._tree_run(st, int(addr, 16), meta, rev, entries, max_insns)
    mo, memo, sp0, tro, _ = ro
    mc, memc, _, trc, ec = rc
    diffs: list[str] = []
    if ec:
        diffs.append(f"C run error: {ec}")
    else:
        dt._neutralize_code_ptrs(memo, memc)
        rk = "void" if ignore_v0 else _return_kind_fixed(names.source_path(addr), addr)
        diffs = dt.compare((mo, memo), (mc, memc), sp0, rk)
        stray = sorted(pg for pg in memc.missing - memo.missing if not ((sp0 - 0x80000) >> 12 <= pg <= sp0 >> 12))
        if stray:
            diffs.append("C touched stray RAM pages: " + ", ".join(f"{pg << 12:08X}" for pg in stray[:8]))
    if diffs:
        idx = dt._first_divergence(tro.events, trc.events, set())
        if idx is not None:
            diffs.append(
                f"first call divergence at #{idx}: "
                f"orig={dt._fmt_ev(tro.events[idx], namer) if idx < len(tro.events) else '<ret>'} vs "
                f"C={dt._fmt_ev(trc.events[idx], namer) if idx < len(trc.events) else '<ret>'}"
            )
    return diffs, mo.icount, mc.icount, len(tro.events)


# ---- Multi-Frame Full-32MB-RAM Savestate Lockstep Helper ----

class LockstepProxy:
    """Read/write proxy applied identically to BOTH Original and Full-C 32 MB RAM images."""

    def __init__(self, S: dict, car: int):
        self.S = S
        self.car = car
        self.body = self.u(car + 0xC)
        self.sub10 = self.u(car + 0x10)
        self.actor = self.u(car + 0xA08)
        self.asub = self.u(self.actor + 0x158) if self.actor else 0

    def u(self, a: int, side: str = "o") -> int:
        return struct.unpack_from("<I", self.S[side]["ram"], a)[0]

    def i(self, a: int, side: str = "o") -> int:
        return struct.unpack_from("<i", self.S[side]["ram"], a)[0]

    def h(self, a: int, side: str = "o") -> int:
        return struct.unpack_from("<h", self.S[side]["ram"], a)[0]

    def f(self, a: int, side: str = "o") -> float:
        return struct.unpack_from("<f", self.S[side]["ram"], a)[0]

    def b(self, a: int, side: str = "o") -> int:
        return self.S[side]["ram"][a]

    def put_u(self, a: int, v: int) -> None:
        for s in self.S.values():
            struct.pack_into("<I", s["ram"], a, v & M32)

    def put_f(self, a: int, v: float) -> None:
        for s in self.S.values():
            struct.pack_into("<f", s["ram"], a, v)

    def put_b(self, a: int, v: int) -> None:
        for s in self.S.values():
            s["ram"][a] = v & 0xFF


def _load_savestate_base(tag: str) -> dict:
    if tag in _SAVESTATE_CACHE:
        return _SAVESTATE_CACHE[tag]
    ss_dir = REPO_ROOT / "work" / "_ss"
    ram0 = (ss_dir / f"{tag}_eeMemory.bin").read_bytes()
    spr0 = (ss_dir / f"{tag}_Scratchpad.bin").read_bytes()
    vu0d = (ss_dir / f"{tag}_vu0Memory.bin").read_bytes()
    vu0m = (ss_dir / f"{tag}_vu0MicroMem.bin").read_bytes()
    img = binary.image()
    fr = sorted((fn.start, fn.end) for fn in binary.functions().values())
    starts = [a for a, _ in fr]
    # Find original C trampoline targets embedded in the savestate
    c2o: dict[int, int] = {}
    for a, e in fr:
        w0, w1 = struct.unpack_from("<II", ram0, a)
        if (w0 >> 26) == 2 and w1 == 0:
            t = (w0 & 0x03FFFFFF) << 2
            if 0x250000 <= t < 0x330000:
                c2o[t] = a
    # Prebuild original RAM image (original code restored + vtable bounce stubs)
    ram_o_base = bytearray(ram0)
    for a, e in fr:
        ram_o_base[a:e] = img.read(a, e - a)
    for t, a in c2o.items():
        struct.pack_into("<II", ram_o_base, t, 0x08000000 | ((a >> 2) & 0x03FFFFFF), 0)
    # Prebuild current-tree C RAM image
    meta = get_tree_meta()
    csegs = {va: data for va, data in meta["seg_data"]}
    ram_c_base = bytearray(ram0)
    for a, e in fr:
        ram_c_base[a:e] = img.read(a, e - a)
    for name, lo in meta["funcs"].items():
        struct.pack_into("<II", ram_c_base, int(name, 16), 0x08000000 | ((lo >> 2) & 0x03FFFFFF), 0)
    for t, a in c2o.items():
        struct.pack_into("<II", ram_c_base, t, 0x08000000 | ((a >> 2) & 0x03FFFFFF), 0)
    tmpl = load_recorded_sample("00143150", "s000.json")
    data = {
        "ram_o_base": bytes(ram_o_base),
        "ram_c_base": bytes(ram_c_base),
        "csegs": csegs,
        "spr0": spr0,
        "vu0d": vu0d.hex(),
        "vu0m": vu0m.hex(),
        "fr": fr,
        "starts": starts,
        "tmpl": tmpl,
        "sp": tmpl["gpr"][29] & M32,
    }
    _SAVESTATE_CACHE[tag] = data
    return data


def run_savestate_lockstep(
    tag: str,
    car_addr: int,
    frames: int,
    *,
    entry: int = 0x00143150,
    dt_sec: float = 1.0 / 60.0,
    setup_fn: Callable[[LockstepProxy], None] | None = None,
    frame_fn: Callable[[LockstepProxy, int], None] | None = None,
    max_insns_per_frame: int = 3_000_000,
) -> tuple[list[tuple[int, int, int, int]], LockstepProxy]:
    """Run `frames` iterations of `entry(car_addr, dt_sec)` in lockstep on full 32 MB RAM.
    Returns (first_frame_diffs [(frame, addr, orig_byte, c_byte), ...], proxy)."""
    base = _load_savestate_base(tag)
    fr, starts = base["fr"], base["starts"]
    sp = base["sp"]
    skip_ranges = [(sp - 0x20000, sp + 0x100), (0x250000, 0x330000)]

    def in_code(a: int) -> bool:
        i = bisect.bisect_right(starts, a) - 1
        return i >= 0 and fr[i][0] <= a < fr[i][1]

    def mkst(ram_bytes: bytes) -> dict:
        st = dict(base["tmpl"])
        st["ram"] = bytearray(ram_bytes)
        st["spr"] = bytearray(base["spr0"])
        st["present"] = None
        st["vu0_data"] = base["vu0d"]
        st["vu0_micro"] = base["vu0m"]
        g = list(st["gpr"])
        g[4] = car_addr
        g[5] = car_addr
        st["gpr"] = g
        fpr = list(st["fpr"])
        fpr[12] = f32_bits(dt_sec)
        st["fpr"] = fpr
        return st

    S = {"o": mkst(base["ram_o_base"]), "c": mkst(base["ram_c_base"])}
    P = LockstepProxy(S, car_addr)
    if setup_fn is not None:
        setup_fn(P)

    def ram_diff_addrs() -> list[int]:
        ro, rc = S["o"]["ram"], S["c"]["ram"]
        out: list[int] = []
        for pg in range(0, len(ro), 0x1000):
            if ro[pg:pg + 0x1000] == rc[pg:pg + 0x1000]:
                continue
            for a in range(pg, pg + 0x1000):
                if ro[a] != rc[a] and not in_code(a) and not any(lo <= a < hi for lo, hi in skip_ranges):
                    out.append(a)
        return out

    base_diff = set(ram_diff_addrs())
    for n in range(frames):
        if frame_fn is not None:
            frame_fn(P, n)
        mo, memo, _, _, _, eo = dt.run_one(S["o"], entry, None, max_insns_per_frame)
        if eo:
            raise AssertionError(f"Lockstep {tag} frame {n}: orig error: {eo}")
        mc, memc, _, _, _, ec = dt.run_one(S["c"], entry, base["csegs"], max_insns_per_frame)
        if ec:
            raise AssertionError(f"Lockstep {tag} frame {n}: C error: {ec}")
        S["o"]["ram"], S["o"]["spr"] = memo.ram, memo.spr
        S["c"]["ram"], S["c"]["spr"] = memc.ram, memc.spr
        cur_diff = [a for a in ram_diff_addrs() if a not in base_diff]
        if cur_diff:
            return [(n, a, S["o"]["ram"][a], S["c"]["ram"][a]) for a in cur_diff[:32]], P
    return [], P


# ---- Base TestCase class for unittest ----

class OracleTestCase(unittest.TestCase):
    """Base unittest.TestCase with bit-exact oracle & branch-reach assertions."""

    def assertOracleMatch(
        self,
        addr: str,
        case: TestCase,
        *,
        label: str = "",
        ret_kind: str | None = None,
        check_v0_even_if_void: bool = False,
        must_reach: tuple[int, ...] | list[int] = (),
        expect_v0: int | None = None,
        expect_v0_s32: int | None = None,
        expect_v0_64: int | None = None,
        expect_f0_bits: int | None = None,
        expect_f0: float | None = None,
        f0_tol: float = 0.0,
        max_insns: int = 500_000,
        allow_reloc_ptrs: bool = False,
        check_canaries: bool = True,
    ) -> OracleResult:
        tag = f"{addr}" + (f" [{label}]" if label else "")
        res = run_oracle(
            addr,
            case,
            ret_kind=ret_kind,
            check_v0_even_if_void=check_v0_even_if_void,
            max_insns=max_insns,
            allow_reloc_ptrs=allow_reloc_ptrs,
            check_canaries=check_canaries,
        )
        if res.diffs:
            msg = f"{tag}: Original vs C MISMATCH ({res.orig_icount} vs {res.c_icount} insns):\n  " + "\n  ".join(res.diffs[:16])
            self.fail(msg)
        for pc in must_reach:
            if pc not in res.orig_pcs:
                self.fail(f"{tag}: test did NOT reach required original PC 0x{pc:08X} (executed {len(res.orig_pcs)} unique PCs)")
        if expect_v0 is not None:
            self.assertEqual(res.v0_32, expect_v0 & M32, f"{tag}: unexpected v0_32 (got 0x{res.v0_32:08X}, expected 0x{expect_v0 & M32:08X})")
        if expect_v0_s32 is not None:
            self.assertEqual(res.v0_s32, expect_v0_s32, f"{tag}: unexpected v0_s32 (got {res.v0_s32}, expected {expect_v0_s32})")
        if expect_v0_64 is not None:
            self.assertEqual(res.v0_64, expect_v0_64 & M64, f"{tag}: unexpected v0_64 (got 0x{res.v0_64:016X}, expected 0x{expect_v0_64 & M64:016X})")
        if expect_f0_bits is not None:
            self.assertEqual(res.f0_bits, expect_f0_bits & M32, f"{tag}: unexpected f0 bits (got 0x{res.f0_bits:08X}, expected 0x{expect_f0_bits & M32:08X})")
        if expect_f0 is not None:
            if math.isnan(expect_f0):
                self.assertTrue(math.isnan(res.f0), f"{tag}: expected NaN f0, got {res.f0}")
            elif f0_tol == 0.0:
                self.assertEqual(res.f0, expect_f0, f"{tag}: unexpected f0 (got {res.f0!r}, expected {expect_f0!r})")
            else:
                self.assertAlmostEqual(res.f0, expect_f0, delta=f0_tol, msg=f"{tag}: unexpected f0")
        return res

    def assertSampleFastMatch(
        self,
        addr: str,
        sample: str = "s000.json",
        *,
        ret_kind: str | None = None,
        max_insns: int = 500_000,
        allow_reloc_ptrs: bool = False,
    ) -> None:
        """Ultra-fast bit-exact Original-vs-C replay using C++ FastContext (zero 32 MB copies).

        Automatically falls back to assertOracleMatch() on IPU hardware accesses, allow_reloc_ptrs,
        or any mismatch so diagnostics remain full-detail byte diffs.
        """
        addr = addr.upper()
        if allow_reloc_ptrs:
            self.assertOracleMatch(addr, TestCase.from_sample(addr, sample), label=sample[:-5], ret_kind=ret_kind, max_insns=max_insns, allow_reloc_ptrs=True)
            return
        ctx = dt._get_ctx()
        if ctx is None:
            self.assertOracleMatch(addr, TestCase.from_sample(addr, sample), label=sample[:-5], ret_kind=ret_kind, max_insns=max_insns)
            return
        from ps2tr.r5900_fast import CTX_MATCH
        orig_addr = int(addr, 16)
        f_lo, f_hi = dt._func_bounds(orig_addr)
        segs, entry, auto_ret = get_compiled_c(addr)
        rk = ret_kind or auto_ret
        p = dt.DT / addr / sample
        key = str(p.resolve())
        cached = _SAMPLE_CACHE.get(key)
        if cached is None:
            if not p.exists():
                raise FileNotFoundError(f"Sample not found: {p}")
            cached = dt._load_sample_sparse(p)
            if len(_SAMPLE_CACHE) >= 256:
                _SAMPLE_CACHE.clear()
            _SAMPLE_CACHE[key] = cached
        st_raw, raw_ram, spr_b = cached
        ctx.set_c_segs(segs)
        ctx.load_sample_sparse(st_raw, raw_ram, spr_b)
        bres, _ = ctx.vary_base(orig_addr, f_lo, f_hi, max_insns, True, reset_cov=True)
        if bres.verdict == CTX_MATCH:
            vr = ctx.vary_case([], orig_addr, entry, rk, max_insns, True, True, True)
            if vr.verdict == CTX_MATCH:
                COVERAGE_TRACKER[addr].update(ctx.get_cov(True))
                CASE_COUNTER[addr] += 1
                return
        # Fallback for IPU / mismatch / special cases (produces detailed byte-diff error if failing)
        self.assertOracleMatch(addr, TestCase.from_sample(addr, sample), label=sample[:-5], ret_kind=rk, max_insns=max_insns)

    def assertMutatedFastMatch(
        self,
        addr: str,
        sample: str,
        muts: list[list],
        *,
        label: str = "",
        ret_kind: str | None = None,
        max_insns: int = 1_000_000,
    ) -> None:
        """Ultra-fast bit-exact replay of compact mutations [['m',a,w,v],['r',r,v],['f',r,v]] via C++ FastContext."""
        addr = addr.upper()
        ctx = dt._get_ctx()
        orig_addr = int(addr, 16)
        f_lo, f_hi = dt._func_bounds(orig_addr)
        segs, entry, auto_ret = get_compiled_c(addr)
        rk = ret_kind or auto_ret
        if ctx is not None:
            from ps2tr.r5900_fast import CTX_MATCH
            p = dt.DT / addr / sample
            key = str(p.resolve())
            cached = _SAMPLE_CACHE.get(key)
            if cached is None:
                if not p.exists():
                    raise FileNotFoundError(f"Sample not found: {p}")
                cached = dt._load_sample_sparse(p)
                if len(_SAMPLE_CACHE) >= 256:
                    _SAMPLE_CACHE.clear()
                _SAMPLE_CACHE[key] = cached
            st_raw, raw_ram, spr_b = cached
            ctx.set_c_segs(segs)
            ctx.load_sample_sparse(st_raw, raw_ram, spr_b)
            # Initialize func bounds & cov_set via vary_base (fast, ~0.2ms)
            bres, _ = ctx.vary_base(orig_addr, f_lo, f_hi, max_insns, True, reset_cov=True)
            if bres.verdict == CTX_MATCH:
                ctx_muts = [
                    ("m", int(m[1]), int(m[2]), 0, int(m[3])) if m[0] == "m"
                    else (m[0], int(m[1]), 0, int(m[2]))
                    for m in muts
                ]
                vr = ctx.vary_case(ctx_muts, orig_addr, entry, rk, max_insns, True, True, True)
                if vr.verdict == CTX_MATCH:
                    COVERAGE_TRACKER[addr].update(ctx.get_cov(True))
                    CASE_COUNTER[addr] += 1
                    return
        # Fallback to full Python oracle for IPU / detailed byte-diff error
        tc = TestCase.from_sample(addr, sample)
        for mu in muts:
            if mu[0] == "m":
                a, w, v = int(mu[1]), int(mu[2]), int(mu[3])
                bs = v.to_bytes(w, "little")
                if a >= 0x70000000:
                    off = a - 0x70000000
                    tc.st["spr"][off:off + w] = bs
                else:
                    tc.write_bytes(a, bs)
            elif mu[0] == "r":
                tc.set_reg(int(mu[1]), int(mu[2]))
            elif mu[0] == "f":
                tc.st["fpr"][int(mu[1])] = int(mu[2]) & M32
        self.assertOracleMatch(addr, tc, label=label or sample[:-5], ret_kind=rk, max_insns=max_insns)

    def assertTreeMatch(
        self,
        addr: str,
        *,
        glob: str = "s*.json",
        max_samples: int = 3,
        max_insns: int = 5_000_000,
        ignore_v0: bool = False,
        mutate_fn: Callable[[dict], None] | None = None,
        revert: set[str] | None = None,
    ) -> None:
        samples = list_samples(addr, glob)[:max_samples]
        self.assertTrue(samples, f"No samples matching {glob} for tree {addr}")
        for sp in samples:
            diffs, oi, ci, ncalls = run_tree_sample(
                addr,
                sp.name,
                max_insns=max_insns,
                ignore_v0=ignore_v0,
                mutate_fn=mutate_fn,
                revert=revert,
            )
            if diffs:
                self.fail(
                    f"tree {addr}/{sp.stem} MISMATCH ({oi} vs {ci} insns, {ncalls} calls):\n  "
                    + "\n  ".join(diffs[:16])
                )
