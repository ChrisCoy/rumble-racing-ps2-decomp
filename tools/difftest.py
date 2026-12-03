"""Differential testing of translated functions against the original machine code, on inputs recorded from the
real game.

  record:  python difftest.py record 0012B190,0012B3A0 --samples 5 --seconds 60
           Boots the ORIGINAL game in PCSX2 (headless), breaks at each function's entry and saves the full machine
           state (GPRs incl. 128-bit, HI/LO, FPRs, 32 MB RAM, scratchpad) to work/difftest/<ADDR>/sNNN.npz.
  replay:  python difftest.py replay 0012B190 [--src work/0012B190/candidate.c]
           For every sample, runs the original code and the compiled C (linked alone at 0x0B000000, all callees =
           ORIGINAL code) in ps2tr/r5900.py from the same state, then compares:
             return registers (v0, v1, f0), callee-saved registers, every RAM byte written (outside the callee's
             own stack frame), and the ordered list of I/O register writes and syscalls.
  status:  python difftest.py status          (samples per function)

Callees run as original code, so a mismatch is attributable to the function under test alone.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import struct
import subprocess
import sys
import threading
import time
import zlib
from pathlib import Path

from elftools.elf.elffile import ELFFile

_REPO_ROOT = Path(__file__).resolve().parent.parent
if str(_REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT))

from ps2tr import ROOT, compiler, load_config, names
from ps2tr.r5900 import M32, M64, RET_MAGIC, Budget, Machine, Memory, Unsupported, f_from_bits, sx32

DT = ROOT / "work" / "difftest"
CODE_BASE = 0x0B000000
GP_BASE = 0x001F16F0
RAM_LO, RAM_HI = 0x00000000, 0x02000000
SYM_RE = re.compile(r"^(?:func|D)_([0-9A-Fa-f]{8})$")


# ---------------------------------------------------------------- recording
def _launch_original():
    import boot_check
    cfg = load_config()["pcsx2"]
    elf = os.path.normpath(load_config()["inputs"]["elf"])
    cmd = [os.path.normpath(cfg["exe"]), "-nogui", "-elf", elf, "--", os.path.normpath(cfg["disc"])]
    subprocess.run(["taskkill", "/F", "/IM", "pcsx2-qt.exe"], capture_output=True)
    proc = subprocess.Popen(cmd)
    stop = threading.Event()
    threading.Thread(target=boot_check.hide_windows_forever, args=(proc.pid, stop), daemon=True).start()
    return proc, stop, cfg


VU_DUMP_CODE = 0x000F1000   # unused RAM between the EE kernel and the ELF (see drive.py MAILBOX at 0x000F0000)
VU_DUMP_BUF = 0x000F2000    # 4 KB micro + 4 KB data
VU_DUMP = [
    0x3C081100, 0x3C09000F, 0x35292000, 0x240A0100,              # t0=0x11000000 t1=buf t2=256 qwords
    0x790B0000, 0x7D2B0000, 0x25080010, 0x25290010, 0x254AFFFF, 0x1540FFFA, 0x00000000,  # lq/sq loop
    0x3C081100, 0x35084000, 0x240A0100,                          # t0=0x11004000 (VU0 data), 256 qwords
    0x790B0000, 0x7D2B0000, 0x25080010, 0x25290010, 0x254AFFFF, 0x1540FFFA, 0x00000000,
]
# I/O registers copied by the same stub (the DebugServer reads I/O space as zeros): IPU, DMA ch3/ch4, DMAC, INTC.
# Used by ps2tr/ipu.py to rebuild the IPU state of a capture. (address, size) -> 8 bytes each at HW_DUMP_BUF.
HW_DUMP_BUF = 0x000F1800
HW_REGS = [(0x10002000, 8), (0x10002010, 4), (0x10002020, 4), (0x10002030, 8),
           (0x1000B000, 4), (0x1000B010, 4), (0x1000B020, 4), (0x1000B030, 4),
           (0x1000B400, 4), (0x1000B410, 4), (0x1000B420, 4), (0x1000B430, 4),
           (0x1000E000, 4), (0x1000E010, 4), (0x1000E020, 4), (0x1000F000, 4), (0x1000F010, 4), (0x1000F520, 4),
           (0x1000D000, 4), (0x1000D010, 4), (0x1000D020, 4), (0x1000D030, 4), (0x1000D080, 4),
           (0x1000D400, 4), (0x1000D410, 4), (0x1000D420, 4), (0x1000D430, 4), (0x1000D480, 4)]


def _hw_dump_code() -> list[int]:
    out, hi = [0x3C090000 | (HW_DUMP_BUF >> 16), 0x35290000 | (HW_DUMP_BUF & 0xFFFF)], None   # t1 = buffer
    for k, (a, n) in enumerate(HW_REGS):
        h = ((a + 0x8000) >> 16) & 0xFFFF
        if h != hi:
            out.append(0x3C080000 | h); hi = h                                       # lui t0, %hi(a)
        out.append((0xDD0A0000 if n == 8 else 0x8D0A0000) | (a & 0xFFFF))           # ld/lw t2, %lo(a)(t0)
        out.append(0xFD2A0000 | (8 * k))                                             # sd t2, 8k(t1)
    return out


VU_DUMP += _hw_dump_code() + [0x1000FFFF, 0x00000000]           # spin (breakpoint here)
VU_DUMP_END = VU_DUMP_CODE + 4 * (len(VU_DUMP) - 2)


def hw_values(raw: bytes) -> dict[str, int]:
    return {f"{a:08X}": int.from_bytes(raw[8 * k:8 * k + n], "little") for k, (a, n) in enumerate(HW_REGS)}


def dump_vu0(c, pc: int, gpr: list[int]) -> tuple[bytes, bytes, dict]:
    """The DebugServer cannot read VU memory, so run a tiny lq/sq copy loop on the EE (game paused at `pc`),
    then restore $t0-$t3 and the PC."""
    c.write(VU_DUMP_CODE, b"".join(w.to_bytes(4, "little") for w in VU_DUMP))
    end = VU_DUMP_END
    c.bp_set(end, temporary=True)
    c.set_pc(VU_DUMP_CODE)
    c.resume()
    ok = c.wait_paused(5)
    try:
        if not ok or c.pc() != end:
            raise RuntimeError(f"VU0 dump did not reach its breakpoint (pc={c.pc():08X})")
        buf = c.read(VU_DUMP_BUF, 0x2000)
        hw = hw_values(c.read(HW_DUMP_BUF, 8 * len(HW_REGS)))
    finally:
        if not c.is_paused():
            c.pause(); c.wait_paused(5)
        c.bp_remove(end)
        for r in (8, 9, 10, 11):
            c.write_reg(0, r, gpr[r])
        c.set_pc(pc)
    return buf[:0x1000], buf[0x1000:], hw


def attach_hw(mem: Memory, st: dict):
    """Samples that captured the I/O registers (st["hw"]) run with the IPU / DMA model (ps2tr/ipu.py)."""
    if st.get("hw"):
        from ps2tr.ipu import IPU
        mem.dev = IPU(mem, {int(k, 16): int(v) for k, v in st["hw"].items()})


def capture(c, pc: int, max_insns: int) -> dict:
    """Registers + the RAM pages the ORIGINAL function touches (found by running it in the interpreter while the
    game is paused, fetching each 4 KB page from PCSX2 on first touch)."""
    st = {"gpr": [int(x) for x in c.regs(0)], "fpr": [int(x) for x in c.regs(2)]}
    for name, cat in (("fcr", 3), ("vu0f", 4), ("vu0i", 5)):
        try:
            st[name] = [int(x) for x in c.regs(cat)]
        except Exception as e:
            st[name + "_err"] = str(e)
    try:
        spr = c.read(0x70000000, 0x4000)
    except Exception:
        spr = bytes(0x4000)
    try:  # VU0 micro/data memory, for vcallms microprograms
        micro, data, hw = dump_vu0(c, pc, st["gpr"])
        st["hw"] = hw
        st["vu0_micro"], st["vu0_data"] = micro.hex(), data.hex()
    except Exception as e:
        st["vu0_err"] = str(e)
    t0 = time.time()
    mem = Memory(bytearray(RAM_HI), bytearray(spr), present=set(), fetch=c.read)
    st["spr_z"] = spr
    try:
        attach_hw(mem, st)
    except Exception as e:
        st["hw_err"] = f"{type(e).__name__}: {e}"
    m = _setup(st, mem)
    err = None
    try:
        m.call(pc, max_insns)
    except Exception as e:
        err = f"{type(e).__name__}: {e}"
    st["orig_err"], st["orig_icount"] = err, m.icount
    st["pages"] = mem.fetched
    st["read_s"] = round(time.time() - t0, 2)
    return st


def save_sample(pc: int, n: int, st: dict, meta: dict) -> Path:
    d = DT / f"{pc:08X}"; d.mkdir(parents=True, exist_ok=True)
    pages = st.pop("pages")
    st["page_list"] = sorted(pages)
    (d / f"s{n:03d}.ram").write_bytes(zlib.compress(b"".join(pages[k] for k in st["page_list"]), 1))
    (d / f"s{n:03d}.spr").write_bytes(zlib.compress(st.pop("spr_z"), 1))
    st["pc"] = pc
    st.update(meta)
    (d / f"s{n:03d}.json").write_text(json.dumps(st))
    return d


def cmd_record(a):
    from ps2tr.pcsx2 import PCSX2
    targets = [int(x, 16) for x in a.funcs.split(",") if x.strip()]
    counts = {t: len(list((DT / f"{t:08X}").glob("s*.json"))) for t in targets}
    proc, stop, cfg = _launch_original()
    try:
        c = None
        for _ in range(40):
            try:
                c = PCSX2(cfg["host"], int(cfg["port"])); c.status(); break
            except Exception:
                c = None; time.sleep(1)
        if c is None:
            print("DebugServer never came up"); return 2
        live = {t for t in targets if counts[t] < a.samples}
        t_wait = time.time()
        while time.time() - t_wait < 60:  # wait for the game ELF to be running before arming breakpoints
            try:
                if 0x00100000 <= c.pc() < 0x02000000:
                    break
            except Exception:
                pass
            time.sleep(0.5)
        c.pause(); c.wait_paused(5)
        for t in live:
            for _ in range(5):
                try:
                    c.bp_set(t, temporary=False); break
                except Exception as e:
                    print("bp_set retry", hex(t), e); time.sleep(1)
                    c = PCSX2(cfg["host"], int(cfg["port"]))
        c.resume()
        t0 = time.time()
        while live and time.time() - t0 < a.seconds:
            if not c.wait_paused(1.0):
                continue
            pc = c.pc()
            if pc in live:
                st = capture(c, pc, a.max_insns)
                n = counts[pc]
                save_sample(pc, n, st, {"t": round(time.time() - t0, 1)})
                counts[pc] += 1
                print(f"{st['t']:6.1f}s sample {pc:08X} #{n}: {len(st['page_list'])} pages, {st['orig_icount']} insns, "
                      f"{st['read_s']}s {st['orig_err'] or ''}", flush=True)
                if counts[pc] >= a.samples:
                    c.bp_remove(pc); live.discard(pc)
            c.resume()
        print("recorded:", {f"{k:08X}": v for k, v in counts.items()})
    finally:
        stop.set(); proc.kill()
        subprocess.run(["taskkill", "/F", "/IM", "pcsx2-qt.exe"], capture_output=True)
    return 0


# ---------------------------------------------------------------- C build for replay
_OPT_LEVELS: dict[str, str] | None = None


def _best_opt(addr: str) -> str:
    global _OPT_LEVELS
    if _OPT_LEVELS is None:
        from ps2tr import load_opt_levels
        _OPT_LEVELS = load_opt_levels()
    return _OPT_LEVELS.get(addr.upper(), "-O1")


_DEPS_MTIME: float | None = None
_TEXT_BLOB: tuple[int, bytes, set[int]] | None = None
_FAST_CTX = None


def _deps_mtime() -> float:
    global _DEPS_MTIME
    if _DEPS_MTIME is None:
        _DEPS_MTIME = compiler.deps_mtime()
    return _DEPS_MTIME


def _text_blob() -> tuple[int, bytes, set[int]]:
    """Cached constant ELF .text pages: (base_va, contiguous_bytes, page_set)."""
    global _TEXT_BLOB
    if _TEXT_BLOB is None:
        from ps2tr import binary
        lo, hi = _text_range()
        p0, p1 = lo >> 12, (hi + 0xFFF) >> 12
        img = binary.image()
        buf = bytearray((p1 - p0) << 12)
        pages = set()
        for pg in range(p0, p1):
            try:
                buf[(pg - p0) << 12:(pg - p0 + 1) << 12] = img.read(pg << 12, 0x1000)
                pages.add(pg)
            except Exception:
                pass
        _TEXT_BLOB = (p0 << 12, bytes(buf), pages)
    return _TEXT_BLOB


def _get_ctx():
    """Per-worker reusable C++ FastContext preloaded with constant ELF .text (None if PS2TR_PY_ONLY=1)."""
    global _FAST_CTX
    if os.environ.get("PS2TR_PY_ONLY") == "1":
        return None
    if _FAST_CTX is None:
        try:
            from ps2tr.r5900_fast import FastContext
            ctx = FastContext()
            base_va, blob, _ = _text_blob()
            ctx.set_text(base_va, blob)
            _FAST_CTX = ctx
        except Exception:
            return None
    return _FAST_CTX


def build_c(addr: str, src: Path, opt: str) -> tuple[dict, int]:
    """Compile+link src alone at CODE_BASE with GCC (ps2tr/compiler.py). Returns (segments {vaddr: bytes}, entry).
    Caches linked segments next to c.elf keyed by src mtime/size, opt, and compiler.deps_mtime()."""
    out = DT / addr / "build"
    cache_p, bin_p = out / "cache.json", out / "segs.bin"
    st_src = src.stat()
    src_key = str(src.resolve())
    dm = _deps_mtime()
    if cache_p.exists() and bin_p.exists():
        try:
            meta = json.loads(cache_p.read_text())
            if (meta.get("src") == src_key and meta.get("mtime_ns") == st_src.st_mtime_ns
                    and meta.get("size") == st_src.st_size and meta.get("opt") == opt
                    and meta.get("deps") == dm):
                raw = bin_p.read_bytes()
                segs, off = {}, 0
                for va, ln in meta["segs"]:
                    segs[va] = raw[off:off + ln]
                    off += ln
                if off == len(raw):
                    return segs, int(meta["entry"])
        except Exception:
            pass
    out.mkdir(parents=True, exist_ok=True)
    obj, exe, abs_s, ld = out / "c.o", out / "c.elf", out / "abs.s", out / "link.ld"
    ok, log = compiler.compile_c(src, obj, opt, ["-DPS2_FULL_BUILD", f"-DPS2_SELF_{addr}"])
    if not ok:
        raise RuntimeError("compile failed:\n" + log)
    abs_s.write_text(compiler.abs_stub(compiler.abs_symbols(obj)))
    ok, log = compiler.assemble(abs_s, out / "abs.o")
    if not ok:
        raise RuntimeError("abs stub failed:\n" + log)
    ld.write_text(compiler.ld_text(CODE_BASE))
    ok, log = compiler.link([str(out / "abs.o"), str(obj)], exe, ld, ["-Wl,-e,0"])
    if not ok:
        raise RuntimeError("link failed:\n" + log)
    segs = {}
    with open(exe, "rb") as f:
        e = ELFFile(f)
        for seg in e.iter_segments():
            if seg.header.p_type == "PT_LOAD":
                segs[seg.header.p_vaddr] = seg.data().ljust(seg.header.p_memsz, b"\0")
        syms = {s.name: s["st_value"] for s in e.get_section_by_name(".symtab").iter_symbols()}
    entry = syms.get(f"func_{addr}")
    if entry is None:
        raise RuntimeError(f"func_{addr} not found in linked C")
    try:
        items = sorted(segs.items())
        bin_p.write_bytes(b"".join(d for _, d in items))
        cache_p.write_text(json.dumps({
            "src": src_key, "mtime_ns": st_src.st_mtime_ns, "size": st_src.st_size,
            "opt": opt, "deps": dm, "entry": entry, "segs": [[va, len(d)] for va, d in items],
        }))
    except Exception:
        pass
    return segs, entry


# ---------------------------------------------------------------- replay
CALLEE_SAVED = [16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30]
FCALLEE = [20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30]


def _retail_code(st: dict, raw: bytes) -> tuple[bytes, list[int]]:
    """The sample's RAM bytes with the retail ELF code put back inside the code range [_text_range()] of every text page.
    The recorder (campaign.py scePadRead stub at 0010EBF0, AI hook at 0017B0D8, ...) patches code in the pages it saves; the
    original and the C run must both execute the retail code. Data outside the range is untouched. Returns (raw, patched pages)."""
    base_va, blob, tpages = _text_blob()
    lo, hi = _text_range()
    pl = st.get("page_list")
    slot = {pg: i for i, pg in enumerate(pl)} if pl is not None else None
    buf = None
    patched: list[int] = []
    for pg in (pl if pl is not None else sorted(tpages)):
        if pg not in tpages:
            continue
        a, b = max(pg << 12, lo), min((pg + 1) << 12, hi)
        if a >= b:
            continue
        off = ((slot[pg] << 12) if slot is not None else (pg << 12)) + (a - (pg << 12))
        if off + (b - a) > len(raw):
            continue
        good = blob[a - base_va:b - base_va]
        if raw[off:off + (b - a)] != good:
            if buf is None:
                buf = bytearray(raw)
            buf[off:off + (b - a)] = good
            patched.append(pg)
    return (bytes(buf) if buf is not None else raw), patched


def _load_sample_sparse(p: Path) -> tuple[dict, bytes, bytes]:
    """Read JSON + decompressed sparse .ram and .spr bytes without allocating a 32 MB Python bytearray. The one loader every
    consumer goes through (load_sample, the C++ fast context, tests/oracle.py), so recorder patches in code pages are undone here."""
    st = json.loads(p.read_text())
    raw = zlib.decompress(p.with_suffix(".ram").read_bytes())
    spr = zlib.decompress(p.with_suffix(".spr").read_bytes())
    raw, _ = _retail_code(st, raw)
    return st, raw, spr


def load_sample(p: Path) -> dict:
    st, raw, spr = _load_sample_sparse(p)
    if "page_list" in st:  # lazy capture: only the pages the original touched
        ram = bytearray(RAM_HI)
        base_va, blob, tpages = _text_blob()
        ram[base_va:base_va + len(blob)] = blob
        for i, pg in enumerate(st["page_list"]):
            ram[pg << 12:(pg + 1) << 12] = raw[i << 12:(i + 1) << 12]
        st["ram"], st["present"] = ram, tpages | set(st["page_list"])
    else:
        st["ram"], st["present"] = bytearray(raw), None
    st["spr"] = bytearray(spr)
    return st


def _regs128(vals: list[int]) -> list[int]:
    # DebugServer GPR values: 128-bit; first 32 entries are r0..r31, then (usually) hi, lo, ...
    return [v & ((1 << 128) - 1) for v in vals]


def _setup(st: dict, mem: Memory) -> Machine:
    m = Machine(mem)
    g = _regs128(st["gpr"])
    m.gpr = g[:32] + [0] * max(0, 32 - len(g))
    m.gpr[0] = 0
    # PCSX2 DebugInterface returns 35 GPR slots: r0..r31, pc (32), hi (33), lo (34)
    if len(g) >= 35:
        m.hi, m.lo = g[33], g[34]
    elif len(g) == 34:
        m.hi, m.lo = g[32], g[33]
    m.fpr = [x & M32 for x in st["fpr"][:32]]
    if st.get("fcr") and len(st["fcr"]) > 31:
        m.fcr31 = st["fcr"][31] & M32
    if st.get("vu0f"):
        for i, v in enumerate(st["vu0f"][:32]):
            m.vf[i] = [(v >> (32 * k)) & M32 for k in range(4)]  # 128-bit value: x in the low word
        m.vf[0] = [0, 0, 0, 0x3F800000]
        if len(st["vu0f"]) > 32:
            acc = st["vu0f"][32]
            m.vu.acc = [(acc >> (32 * k)) & M32 for k in range(4)]
    if st.get("vu0i"):
        for i, v in enumerate(st["vu0i"][:32]):
            m.vi[i] = v & M32
        m.vi[0] = 0
        m.vi[20] = (m.vi[20] & 0x7FFFFF) | 0x3F800000
        if len(st["vu0i"]) > 22:
            m.q = st["vu0i"][22] & M32
        m.vu.statusflag = m.vi[16] & 0xFFF
        m.vu.mac = m.vi[17] & 0xFFFF
        m.vu.clipflag = m.vi[18] & 0xFFFFFF
    for name, buf in (("vu0_micro", m.vu.micro), ("vu0_data", m.vu.data)):
        if st.get(name):
            buf[:] = bytes.fromhex(st[name])
    return m


def run_one(st: dict, entry: int, segs: dict | None, max_insns: int, trace=None):
    mem = Memory(bytearray(st["ram"]), bytearray(st["spr"]),
                 present=set(st["present"]) if st.get("present") is not None else None)
    if segs:
        for va, data in segs.items():
            mem.add_region(va, data)
    attach_hw(mem, st)
    m = _setup(st, mem)
    m.trace = trace
    sp0 = m.gpr[29] & M32
    before = list(m.gpr)
    fbefore = list(m.fpr)
    err = None
    try:
        m.call(entry, max_insns)
    except (Unsupported, Budget) as e:
        err = f"{type(e).__name__}: {e}"
    except Exception as e:  # interpreter bug or wild pointer
        err = f"{type(e).__name__}: {e}"
    return m, mem, sp0, before, fbefore, err


def _strip_attributes(text: str) -> str:
    """Remove every `__attribute__((...))` with balanced parentheses (`optimize("O1")` nests, which a regex cannot match)."""
    out, i = [], 0
    while True:
        j = text.find("__attribute__", i)
        if j < 0:
            out.append(text[i:])
            return "".join(out)
        k = j + len("__attribute__")
        while k < len(text) and text[k].isspace():
            k += 1
        if k >= len(text) or text[k] != "(":
            out.append(text[i:k])
            i = k
            continue
        depth, instr = 0, False
        while k < len(text):
            ch = text[k]
            if instr:
                if ch == "\\":
                    k += 1
                elif ch == '"':
                    instr = False
            elif ch == '"':
                instr = True
            elif ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0:
                    k += 1
                    break
            k += 1
        out.append(text[i:j] + " ")
        i = k


def return_kind(src: Path, addr: str) -> str:
    """'void' | 'float' | 'int' | 'int64' from the C definition (unknown -> 'int')."""
    text = names.read_canonical(src)  # the definition is searched as func_<ADDR>; sources may use readable names
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    text = _strip_attributes(text)
    m = re.search(r"(?:^|[;}\n])([^;{}()#]*?)\bfunc_" + addr + r"\s*\([^;{]*\)\s*\{", text, re.I)
    if not m:
        return "int"
    head = m.group(1).split("*/")[-1].splitlines()[-1] if m.group(1).strip() else ""
    t = re.sub(r"__attribute__\s*\(\(.*?\)\)|\b(static|inline|extern|const|volatile)\b", " ", head).strip()
    if "*" in t:
        return "int"
    if re.search(r"\bvoid$", t):
        return "void"
    if re.search(r"\b(f32|float)$", t):
        return "float"
    if re.search(r"\b(u64|s64|long long)$", t):
        return "int64"
    return "int"


# EE kernel syscall number -> argument count (negative numbers are the i-variants)
SYSCALL_ARGS = {0x02: 3, 0x10: 3, 0x11: 2, 0x12: 3, 0x13: 2, 0x14: 1, 0x15: 1, 0x16: 1, 0x17: 1, 0x20: 1, 0x21: 1,
                0x22: 2, 0x23: 0, 0x24: 0, 0x25: 1, 0x29: 2, 0x2A: 2, 0x2B: 1, 0x2C: 1, 0x2F: 0, 0x30: 2, 0x31: 2,
                0x32: 0, 0x33: 1, 0x34: 1, 0x37: 1, 0x38: 1, 0x3C: 4, 0x3D: 2, 0x3E: 0, 0x40: 1, 0x41: 1, 0x42: 1,
                0x43: 1, 0x44: 1, 0x45: 1, 0x47: 2, 0x48: 2, 0x64: 1, 0x70: 0, 0x71: 1, 0x76: 1, 0x77: 2, 0x78: 0,
                0x79: 2, 0x7A: 1}


def compare(o, c, sp0: int, ret: str = "int") -> list[str]:
    (mo, memo), (mc, memc) = o, c
    diffs = []
    for r, nm in ((2, "v0"), (3, "v1")):
        if ret in ("void", "float") or r == 3:  # EABI returns 64-bit values in v0 alone; v1 is scratch
            continue
        a, b = (mo.r(r), mc.r(r)) if ret == "int64" else (mo.r(r) & M32, mc.r(r) & M32)
        if a != b:
            diffs.append(f"{nm}: orig {a:X} c {b:X}")
    if ret == "float" and mo.fpr[0] != mc.fpr[0]:
        diffs.append(f"f0: orig {mo.fpr[0]:08X} ({f_from_bits(mo.fpr[0]):g}) c {mc.fpr[0]:08X} ({f_from_bits(mc.fpr[0]):g})")
    for r in CALLEE_SAVED:
        if mo.gpr[r] != mc.gpr[r]:
            diffs.append(f"callee-saved ${r}: orig {mo.gpr[r]:X} c {mc.gpr[r]:X}")
    for r in FCALLEE:
        if mo.fpr[r] != mc.fpr[r]:
            diffs.append(f"callee-saved $f{r}: orig {mo.fpr[r]:08X} c {mc.fpr[r]:08X}")
    if mo.vu.data != mc.vu.data:
        vbad = [i for i in range(len(mo.vu.data)) if mo.vu.data[i] != mc.vu.data[i]]
        s0, s1 = vbad[0], min(vbad[0] + 16, len(mo.vu.data))
        diffs.append(f"vu0_data 1100{0x4000 + s0:04X}.. ({len(vbad)} bytes): "
                     f"orig {bytes(mo.vu.data[s0:s1]).hex()} c {bytes(mc.vu.data[s0:s1]).hex()}")
    # memory: union of written bytes, excluding the dead stack area below the entry $sp
    lo_stack = sp0 - 0x10000
    keys = sorted(k for k in (memo.written | memc.written) if not (lo_stack <= k < sp0))
    bad = [k for k in keys if memo.byte_at(k) != memc.byte_at(k)]
    if bad:
        runs, start, prev = [], bad[0], bad[0]
        for k in bad[1:] + [None]:
            if k is None or k != prev + 1:
                runs.append((start, prev)); start = k
            if k is not None:
                prev = k
        for s, e in runs[:12]:
            n = e - s + 1
            ob = bytes(memo.byte_at(k) for k in range(s, min(e + 1, s + 16))).hex()
            cb = bytes(memc.byte_at(k) for k in range(s, min(e + 1, s + 16))).hex()
            diffs.append(f"mem {s:08X}..+{n}: orig {ob} c {cb}")
        if len(runs) > 12:
            diffs.append(f"... {len(runs) - 12} more differing memory ranges ({len(bad)} bytes total)")
    def norm(ev):  # a pointer into the function's own stack frame may legitimately differ (frame layout)
        st = lambda v: "<stack>" if isinstance(v, int) and lo_stack <= (v & 0x0FFFFFFF) < sp0 else v  # noqa: E731
        if ev[0] == "io":
            return ev[:3] + (st(ev[3]),)
        if ev[0] == "syscall":  # compare only the argument registers the EE kernel call actually reads
            n = SYSCALL_ARGS.get(abs(ev[1]), 4)
            return ev[:2] + tuple(st(x) for x in ev[2:2 + n])
        return ev
    if memo.dev is not None and memc.dev is not None and memo.dev.summary() != memc.dev.summary():
        diffs.append(f"IPU/DMA end state: orig {memo.dev.summary()} c {memc.dev.summary()}")
    eo, ec = [norm(e) for e in memo.events], [norm(e) for e in memc.events]
    if eo != ec:
        i = next((i for i in range(min(len(eo), len(ec))) if eo[i] != ec[i]), min(len(eo), len(ec)))
        diffs.append(f"I/O+syscall events differ at #{i} (orig {len(eo)} events, c {len(ec)}): "
                     f"orig {eo[i] if i < len(eo) else None} c {ec[i] if i < len(ec) else None}")
    return diffs


def cmd_replay(a):
    addr = a.addr.upper()
    src = Path(a.src) if a.src else names.source_path(addr)
    opt = a.opt or _best_opt(addr)
    samples = sorted((DT / addr).glob(a.glob))[: a.max]
    if not samples:
        print(f"{addr}: no samples (run: difftest.py record {addr})"); return 2
    try:
        segs, entry = build_c(addr, src, opt)
    except RuntimeError as e:
        print(f"{addr}: BUILD ERROR {e}"); return 3
    ret = return_kind(src, addr)
    res = {"pass": 0, "fail": 0, "skip": 0}
    v0s = []  # (orig v0, C v0) when C is void: the original may still return a constant a caller sees
    ctx = _get_ctx()
    orig_addr = int(addr, 16)
    if ctx is not None:
        ctx.set_c_segs(segs)
        from ps2tr.r5900_fast import CTX_MATCH
    for sp in samples:
        if ctx is not None:
            st_raw, raw_ram, spr_b = _load_sample_sparse(sp)
            ctx.load_sample_sparse(st_raw, raw_ram, spr_b)
            pr = ctx.replay_pair(orig_addr, entry, ret, a.max_insns, True)
            if pr.verdict == CTX_MATCH:
                if ret == "void":
                    v0s.append((pr.orig_v0_32, pr.c_v0_32))
                res["pass"] += 1
                print(f"  {sp.stem}: ok ({pr.orig_icount} vs {pr.c_icount} insns, {pr.orig_written} bytes written, "
                      f"{pr.orig_events} events)")
                continue
        st = load_sample(sp)
        mo, memo, sp0, *_rest, eo = run_one(st, orig_addr, None, a.max_insns)
        if eo:
            res["skip"] += 1
            print(f"  {sp.stem}: SKIP original run: {eo}")
            continue
        mc, memc, _, *_r2, ec = run_one(st, entry, segs, a.max_insns)
        if ec:
            res["fail"] += 1
            print(f"  {sp.stem}: FAIL C run: {ec} (orig ran {mo.icount} insns)")
            continue
        d = compare((mo, memo), (mc, memc), sp0, ret)
        if ret == "void":
            v0s.append((mo.r(2) & M32, mc.r(2) & M32))
        # pages the sample lacks that the ORIGINAL also read (harvested/crafted samples carry the caller's pages) are
        # not C strays (same rule as vary/tree)
        stray = sorted(pg for pg in memc.missing - memo.missing if not ((sp0 - 0x10000) >> 12 <= pg <= sp0 >> 12))
        if stray:
            d.append("C touched RAM the original never touched: " + ", ".join(f"{pg << 12:08X}" for pg in stray[:8]))
        if d:
            res["fail"] += 1
            print(f"  {sp.stem}: FAIL ({mo.icount} vs {mc.icount} insns)")
            for x in d[:a.show]:
                print("      " + x)
        else:
            res["pass"] += 1
            print(f"  {sp.stem}: ok ({mo.icount} vs {mc.icount} insns, {len(memo.written)} bytes written, "
                  f"{len(memo.events)} events)")
    if v0s and len({o for o, _ in v0s}) == 1 and v0s[0][0] < 0x10000 and any(o != c for o, c in v0s):
        print(f"  NOTE: C is void but the original returned v0={v0s[0][0]:X} in every sample (C: "
              f"{', '.join(f'{c:X}' for _, c in v0s[:3])}). If any caller - or a caller's caller that returns "
              f"without setting v0 - reads it, return it (00184A60 returned 001A5C30's v0).")
    verdict = "MATCH" if res["fail"] == 0 and res["pass"] > 0 else ("MISMATCH" if res["fail"] else "UNTESTED")
    print(f"{addr} [{src.name} {opt}]: {verdict} {res}")
    return 0 if verdict == "MATCH" else 1


def _replay_proc(addr: str) -> tuple[str, str, str]:
    import contextlib, io
    buf = io.StringIO()
    ns = argparse.Namespace(addr=addr, src=None, opt=None, max=50, max_insns=3_000_000, show=12, glob="s*.json")
    try:
        with contextlib.redirect_stdout(buf):
            cmd_replay(ns)
    except Exception as e:
        buf.write(f"ERROR: {type(e).__name__}: {e}\n")
    lines = buf.getvalue().strip().splitlines()
    last = lines[-1] if lines else ""
    m = re.search(r"\]: (MATCH|MISMATCH|UNTESTED)|BUILD ERROR", last)
    verdict = (m.group(1) or "BUILD_ERROR") if m else "ERROR"
    return addr, verdict, chr(10).join(lines[-40:])


def cmd_replayall(a):
    """Replay every function with samples (in parallel); writes work/difftest/_report.json and prints a summary."""
    from concurrent.futures import ProcessPoolExecutor, as_completed
    addrs = sorted(d.name for d in DT.glob("*") if d.is_dir() and not d.name.startswith("_") and any(d.glob("s*.json")))
    if a.only:
        want = {x.strip().upper() for x in a.only.split(",")}
        addrs = [x for x in addrs if x in want]
    rep_p = DT / "_report.json"
    report = json.loads(rep_p.read_text()) if rep_p.exists() else {}
    if a.changed:  # only functions whose verdict is not MATCH yet or whose samples/source changed since last report
        addrs = [x for x in addrs if report.get(x, {}).get("verdict") != "MATCH"
                 or report[x].get("mtime", 0) < max(names.source_path(x).stat().st_mtime,
                                                     max(f.stat().st_mtime for f in (DT / x).glob("s*.json")))]
    print(f"replaying {len(addrs)} functions with {a.jobs} jobs", flush=True)
    with ProcessPoolExecutor(a.jobs) as ex:
        futs = {ex.submit(_replay_proc, x): x for x in addrs}
        for i, f in enumerate(as_completed(futs), 1):
            try:
                addr, verdict, out = f.result()
            except Exception as e:
                addr, verdict, out = futs[f], "ERROR", str(e)
            report[addr] = {"verdict": verdict, "out": out, "mtime": time.time()}
            if verdict != "MATCH":
                print(f"[{i}/{len(addrs)}] {addr} {verdict}", flush=True)
            if i % 25 == 0:
                rep_p.write_text(json.dumps(report, indent=1))
    rep_p.write_text(json.dumps(report, indent=1))
    from collections import Counter
    c = Counter(v["verdict"] for v in report.values())
    print("summary:", dict(c))
    return 0


# ---------------------------------------------------------------- state variation (RAC1-native oracle style)
# The RAC1-native oracle does not only replay recorded states: each check "varies the state the function reads"
# (a state byte, a timer, the pad, the random seed, a position) and compares original vs port on every case,
# rejecting cases the original itself cannot run (its "trial guard"). Recorded samples alone leave branches
# unexercised ("samples don't reach those branches"); `vary` derives new cases from each sample instead, and keeps
# the cases that reach new instructions of the original as parents of further cases (coverage-guided).
class TrackMemory(Memory):
    """Memory that also records every read inside RAM / scratchpad: key -> [width, read by the function itself]."""

    def __init__(self, *a, **k):
        super().__init__(*a, **k)
        self.reads: dict[int, list] = {}
        self.machine = None
        self.own = (0, 0)   # [lo, hi) of the function under test: reads from there weigh more

    def read(self, a: int, n: int) -> int:
        buf, _off, key = self._loc(a)
        if buf is self.ram or buf is self.spr:
            e = self.reads.get(key)
            mine = self.machine is not None and self.own[0] <= self.machine.pc < self.own[1]
            if e is None:
                self.reads[key] = [n, mine]
            else:
                e[0] = max(e[0], n)
                e[1] = e[1] or mine
        return super().read(a, n)


_TEXT: tuple[int, int] | None = None


def _text_range() -> tuple[int, int]:
    """[lo, hi) of the original code (reads there are instruction fetches / constant code, never mutated)."""
    global _TEXT
    if _TEXT is None:
        from ps2tr import binary
        fs = binary.functions()
        _TEXT = (min(f.start for f in fs.values()), max(f.end for f in fs.values()))
    return _TEXT


def _func_bounds(addr: int) -> tuple[int, int]:
    from ps2tr import binary
    f = binary.functions().get(addr)
    return (f.start, f.end) if f else (addr, addr + 4)


def _is_ptr(v: int) -> bool:
    """A 32-bit value that is (very likely) an address: mutating it only crashes the original (rejected anyway)."""
    v &= M32
    top, low = v >> 28, v & 0x0FFFFFFF
    if top in (0, 2, 3, 8, 9, 0xA) and 0x00080000 <= low < 0x02000000:
        return True
    return 0x70000000 <= v < 0x70004000 or 0x10000000 <= v < 0x14000000


def _get(st: dict, key: int, w: int) -> int:
    if key >= 0x70000000:
        o = key - 0x70000000
        return int.from_bytes(st["spr"][o:o + w], "little")
    return int.from_bytes(st["ram"][key:key + w], "little")


def _put(st: dict, key: int, w: int, v: int):
    if key >= 0x70000000:
        o = key - 0x70000000
        st["spr"][o:o + w] = v.to_bytes(w, "little")
    else:
        st["ram"][key:key + w] = v.to_bytes(w, "little")


def _func_consts(addr: int) -> list[int]:
    """Immediates the original compares / masks with (li, slti/sltiu, andi): values worth trying (AFL 'cmplog')."""
    from ps2tr import binary
    f = binary.functions().get(addr)
    if not f:
        return []
    out = set()
    hi: dict[int, int] = {}                 # register -> value of its last lui
    for i in binary.original_insns(f):
        w = i.word
        op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
        simm = imm - 0x10000 if imm & 0x8000 else imm
        if op == 15:                        # lui: a high mask / constant (lui+ori below)
            hi[rt] = imm << 16
            if imm & 0x7F80 != 0x3F80 and imm < 0x1000:   # small flag masks, not float constants / addresses
                out.add(imm << 16)
        elif op == 13 and rs in hi and rs:  # lui rX, hi ; ori rY, rX, lo -> full 32-bit mask
            v = hi[rs] | imm
            if not _is_ptr(v):
                out.add(v)
        if op in (9, 13) and rs == 0:       # li (addiu/ori rX, zero, imm)
            out.add(simm if op == 9 else imm)
        elif op in (10, 11):                # slti / sltiu: the bound and its neighbour
            out.update((simm, simm - 1))
        elif op == 12 and imm:              # andi mask: the flag bits
            out.add(imm)
    return sorted(x for x in out if x not in (0, 1, -1))


def _mutate(rng, v: int, w: int, allow_float: bool = True, consts=()) -> int | None:
    """A new value for a slot (ints: 0/1/-1/+-1/bit flips/small randoms/the function's own compare constants;
    plausible floats: scale/negate/zero)."""
    from ps2tr.r5900 import f_to_bits
    bits = 8 * w
    mask = (1 << bits) - 1
    if w == 4 and _is_ptr(v):
        return None
    if w == 4 and allow_float and v & 0x7FFFFFFF and 0x60 <= ((v >> 23) & 0xFF) <= 0x9F:
        x = f_from_bits(v)
        y = rng.choice([x * rng.uniform(0.5, 1.5), -x, 0.0, x * 2.0, x * 0.5, x + abs(x) * rng.choice((-1e-3, 1e-3)),
                        rng.uniform(-2.0 * abs(x), 2.0 * abs(x))])
        nv = f_to_bits(y)
    elif consts and rng.random() < 0.35:
        c = rng.choice(consts)
        nv = rng.choice((c, c + 1, c - 1, v | c, v & ~c))
    else:
        sv = v - (1 << bits) if v >> (bits - 1) else v
        k = rng.randrange(8)
        nv = [0, 1, -1, sv + 1, sv - 1, v ^ (1 << rng.randrange(min(bits, 8))),
              rng.randrange(0, max(4, 2 * abs(sv) + 2)), v ^ (1 << rng.randrange(bits))][k]
    nv &= mask
    return nv if nv != v else (v ^ 1) & mask


def _slots(reads: dict[int, list], present, sp0: int) -> tuple[list[tuple[int, int]], list[int]]:
    """Mutable read slots (key, width) and their weights (read by the function itself: 4, by a callee: 1)."""
    lo, hi = _text_range()
    out, wts, seen = [], [], set()
    for key, (n, mine) in sorted(reads.items()):
        if lo <= key < hi or sp0 - 0x10000 <= key < sp0:  # code, or the function's own frame (locals / saved regs)
            continue
        if key < 0x70000000 and present is not None and (key >> 12) not in present:
            continue
        parts = [(key, n)] if n <= 4 else [(key + 4 * i, 4) for i in range(n // 4)]
        for k, w in parts:
            if k not in seen:
                seen.add(k)
                out.append((k, w))
                wts.append(4 if mine else 1)
    return out, wts


def _new_muts(st: dict, slots, wts, rng, consts=()) -> list[tuple]:
    """1-3 slot changes and/or argument-register changes: [('m', key, w, old, new) | ('r', reg, old, new) |
    ('f', reg, old, new)] (old values are taken from st, the state the changes apply to)."""
    from ps2tr.r5900 import f_to_bits
    muts = []
    if slots:
        picks = set(rng.choices(slots, wts, k=rng.choice((1, 1, 1, 2, 2, 3))))
        for key, w in sorted(picks):
            old = _get(st, key, w)
            new = _mutate(rng, old, w, consts=consts)
            if new is not None:
                muts.append(("m", key, w, old, new))
    p_int, p_flt = (0.3, 0.15) if slots else (0.6, 0.6)  # pure-register functions: the arguments are all there is
    for _ in range(6):
        if rng.random() < p_int:  # an integer argument register a0..a3
            r = rng.randrange(4, 8)
            old = st["gpr"][r] & M32
            new = _mutate(rng, old, 4, allow_float=False, consts=consts)
            if new is not None:
                muts.append(("r", r, old, new))
        if rng.random() < p_flt:  # a float argument register f12..f15
            r = rng.randrange(12, 16)
            old = st["fpr"][r] & M32
            new = _mutate(rng, old, 4) if old & 0x7FFFFFFF else f_to_bits(rng.choice((1.0, -1.0, 0.5, rng.uniform(-100, 100))))
            if new is not None:
                muts.append(("f", r, old, new))
        if muts:
            break
    return muts


def _apply(st: dict, muts: list[tuple]) -> dict:
    v = dict(st)
    v["ram"], v["spr"] = bytearray(st["ram"]), bytearray(st["spr"])
    v["gpr"], v["fpr"] = list(st["gpr"]), list(st["fpr"])
    for mu in muts:
        if mu[0] == "m":
            _put(v, mu[1], mu[2], mu[4])
        elif mu[0] == "r":
            v["gpr"][mu[1]] = (v["gpr"][mu[1]] & ~M64) | (sx32(mu[3]) & M64)  # 32-bit value, sign-extended
        else:
            v["fpr"][mu[1]] = mu[3]
    return v


def _desc(muts: list[tuple]) -> str:
    out = []
    for mu in muts:
        if mu[0] == "m":
            out.append(f"[{mu[1]:08X}].{mu[2] * 8} {mu[3]:X}->{mu[4]:X}")
        elif mu[0] == "r":
            out.append(f"a{mu[1] - 4} {mu[2]:X}->{mu[3]:X}")
        else:
            out.append(f"f{mu[1]} {mu[2]:08X}->{mu[3]:08X}")
    return " ".join(out)


def _save_variant(addr: str, base: Path, v: dict, info: dict) -> Path:
    d = DT / addr
    n = len(list(d.glob("v*.json")))
    raw = json.loads(base.read_text())
    raw["gpr"], raw["fpr"] = v["gpr"], v["fpr"]
    raw["vary"] = info
    pages = raw.get("page_list")
    data = b"".join(bytes(v["ram"][pg << 12:(pg + 1) << 12]) for pg in pages) if pages else bytes(v["ram"])
    (d / f"v{n:03d}.ram").write_bytes(zlib.compress(data, 1))
    (d / f"v{n:03d}.spr").write_bytes(zlib.compress(bytes(v["spr"]), 1))
    p = d / f"v{n:03d}.json"
    p.write_text(json.dumps(raw))
    return p


def _uncovered(cov: set[int], lo: int, hi: int) -> tuple[int, list[str]]:
    miss = [a for a in range(lo, hi, 4) if a not in cov]
    runs, out = [], []
    for a in miss:
        if runs and runs[-1][1] == a - 4:
            runs[-1][1] = a
        else:
            runs.append([a, a])
    for s, e in runs:
        out.append(f"{s:08X}-{e:08X} ({(e - s) // 4 + 1})")
    return len(miss), out


def cmd_vary(a):
    rc = 0
    for addr in [x.strip().upper() for x in a.addr.split(",") if x.strip()]:
        rc |= _vary_one(a, addr)
    return rc


def _new_muts_ctx(ctx, st_raw: dict, parent: list[tuple], slots, wts, rng, consts=()) -> list[tuple]:
    """Same exact RNG sequence as _new_muts, reading base memory via ctx.read_base() + parent overlay (zero 32 MB copies)."""
    from ps2tr.r5900 import f_to_bits
    ov_mem: dict[int, int] = {}
    ov_gpr: dict[int, int] = {}
    ov_fpr: dict[int, int] = {}
    for mu in parent:
        if mu[0] == "m":
            for i, b in enumerate(mu[4].to_bytes(mu[2], "little")):
                ov_mem[mu[1] + i] = b
        elif mu[0] == "r":
            ov_gpr[mu[1]] = mu[3] & M32
        else:
            ov_fpr[mu[1]] = mu[3] & M32

    def read_slot(key: int, w: int) -> int:
        if not ov_mem:
            return ctx.read_base(key, w)
        base_v = ctx.read_base(key, w)
        if not any((key + i) in ov_mem for i in range(w)):
            return base_v
        bs = bytearray(base_v.to_bytes(w, "little"))
        for i in range(w):
            b = ov_mem.get(key + i)
            if b is not None:
                bs[i] = b
        return int.from_bytes(bs, "little")

    muts = []
    if slots:
        picks = set(rng.choices(slots, wts, k=rng.choice((1, 1, 1, 2, 2, 3))))
        for key, w in sorted(picks):
            old = read_slot(key, w)
            new = _mutate(rng, old, w, consts=consts)
            if new is not None:
                muts.append(("m", key, w, old, new))
    p_int, p_flt = (0.3, 0.15) if slots else (0.6, 0.6)
    for _ in range(6):
        if rng.random() < p_int:
            r = rng.randrange(4, 8)
            old = ov_gpr[r] if r in ov_gpr else (st_raw["gpr"][r] & M32)
            new = _mutate(rng, old, 4, allow_float=False, consts=consts)
            if new is not None:
                muts.append(("r", r, old, new))
        if rng.random() < p_flt:
            r = rng.randrange(12, 16)
            old = ov_fpr[r] if r in ov_fpr else (st_raw["fpr"][r] & M32)
            new = _mutate(rng, old, 4) if old & 0x7FFFFFFF else f_to_bits(rng.choice((1.0, -1.0, 0.5, rng.uniform(-100, 100))))
            if new is not None:
                muts.append(("f", r, old, new))
        if muts:
            break
    return muts


def _vary_one(a, addr: str) -> int:
    import random
    src = Path(a.src) if a.src else names.source_path(addr)
    opt = a.opt or _best_opt(addr)
    samples = sorted((DT / addr).glob(a.glob))[: a.max]
    if not samples:
        print(f"{addr}: no samples (run: difftest.py record {addr})")
        return 2
    try:
        segs, entry = build_c(addr, src, opt)
    except RuntimeError as e:
        print(f"{addr}: BUILD ERROR {e}")
        return 3
    ret = return_kind(src, addr)
    orig_addr = int(addr, 16)
    f_lo, f_hi = _func_bounds(orig_addr)
    in_f = lambda s: {x for x in s if f_lo <= x < f_hi}  # noqa: E731
    consts = _func_consts(orig_addr)
    fsamp, _, fcase = a.focus.partition(":")
    fcase = int(fcase) if fcase else None
    res = {"pass": 0, "fail": 0, "rejected": 0, "same": 0, "new_cov": 0}
    cov_base: set[int] = set()
    cov_all: set[int] = set()
    saved = 0
    t0 = time.time()
    reach = {int(x, 16) for x in (getattr(a, "reach", "") or "").split(",") if x.strip()}
    reach_got: dict[int, int] = {}
    def _try_reach(sp_, v_, ocov_, k_, muts_):
        hit = [t for t in reach if t in ocov_ and reach_got.get(t, 0) < getattr(a, "reach_max", 3)]
        if hit:
            p_ = _save_variant(addr, sp_, v_, {"base": sp_.stem, "seed": a.seed, "case": k_, "muts": _desc(muts_),
                                               "reach": [f"{t:08X}" for t in hit]})
            for t in hit:
                reach_got[t] = reach_got.get(t, 0) + 1
            print(f"  {sp_.stem}:{k_} REACH {','.join(f'{t:08X}' for t in hit)} -> saved {p_.name}", flush=True)
    print(f"{addr} vary [{src.name} {opt}] seed {a.seed}: {len(samples)} samples x {a.cases} cases", flush=True)

    ctx = _get_ctx()
    if ctx is not None:
        from ps2tr.r5900_fast import CTX_MATCH, CTX_NEED_IPU, CTX_REJECTED
        ctx.set_c_segs(segs)
        _, _, tpages = _text_blob()
        first_ctx_sample = True

    for sp in samples:
        if fsamp and fsamp != sp.stem:
            continue

        # ---- Fast C++ FastContext path (zero 32 MB copies per variant!) ----
        use_fast = False
        if ctx is not None:
            st_raw, raw_ram, spr_b = _load_sample_sparse(sp)
            ctx.load_sample_sparse(st_raw, raw_ram, spr_b)
            bres, reads = ctx.vary_base(orig_addr, f_lo, f_hi, a.max_insns, True, reset_cov=first_ctx_sample)
            if bres.verdict == CTX_MATCH:
                use_fast = True
                first_ctx_sample = False
                sp0 = st_raw["gpr"][29] & M32
                present = (tpages | set(st_raw["page_list"])) if "page_list" in st_raw else None
                slots, wts = _slots(reads, present, sp0)
                if not slots and a.verbose:
                    print(f"  {sp.stem}: no mutable memory reads: varying argument registers only")
                corpus: list[list[tuple]] = [[]]
                st_full = None  # lazily materialized ONLY if a variant fails or triggers IPU!
                for k in range(a.cases):
                    if a.time and time.time() - t0 > a.time:
                        print(f"  (time cap {a.time}s reached)")
                        break
                    rng = random.Random(f"{a.seed}:{sp.stem}:{k}")
                    parent = corpus[-1] if len(corpus) > 1 and rng.random() < 0.5 else rng.choice(corpus)
                    muts = parent + _new_muts_ctx(ctx, st_raw, parent, slots, wts, rng, consts)
                    if len(muts) == len(parent):
                        continue
                    run_c = (fcase is None or k == fcase)
                    vr = ctx.vary_case(muts, orig_addr, entry, ret, a.max_insns, True, bool(a.strict), run_c)
                    if vr.verdict == CTX_REJECTED:
                        res["rejected"] += 1
                        continue
                    if vr.verdict != CTX_NEED_IPU:
                        if vr.has_new_cov:
                            res["new_cov"] += 1
                            corpus.append(muts)
                            if reach:
                                if st_full is None:
                                    st_full = load_sample(sp)
                                rv = _apply(st_full, muts)
                                rcov = set()
                                run_one(rv, orig_addr, None, a.max_insns, trace=rcov)
                                _try_reach(sp, rv, rcov, k, muts)
                        if vr.is_same:
                            res["same"] += 1
                        if not run_c:
                            continue
                        if vr.verdict == CTX_MATCH:
                            res["pass"] += 1
                            if a.verbose:
                                print(f"  {sp.stem}:{k} ok    {_desc(muts)}{'  +cov' if vr.has_new_cov else ''}")
                            continue
                    # Detailed fallback ONLY on MISMATCH / C_ERR / NEED_IPU
                    if st_full is None:
                        st_full = load_sample(sp)
                    v = _apply(st_full, muts)
                    ocov = set()
                    mo, memo, vsp0, *_r, eo = run_one(v, orig_addr, None, a.max_insns, trace=ocov)
                    if vr.verdict == CTX_NEED_IPU:
                        stray_o = {pg for pg in memo.missing if not ((vsp0 - 0x10000) >> 12 <= pg <= vsp0 >> 12)}
                        if eo or (a.strict and stray_o):
                            res["rejected"] += 1
                            continue
                        new_f = in_f(ocov) - (in_f(cov_all) | ctx.get_cov(True))
                        if new_f:
                            res["new_cov"] += 1
                            corpus.append(muts)
                        cov_all |= ocov
                        if not run_c:
                            continue
                    mc, memc, _, *_r2, ec = run_one(v, entry, segs, a.max_insns)
                    tag = f"{sp.stem}:{k}"
                    if ec:
                        d = [f"C run: {ec} (orig ran {mo.icount} insns)"]
                    else:
                        d = compare((mo, memo), (mc, memc), vsp0, ret)
                        stray = sorted(pg for pg in memc.missing - memo.missing if not ((vsp0 - 0x10000) >> 12 <= pg <= vsp0 >> 12))
                        if stray:
                            d.append("C touched RAM the original never touched: " + ", ".join(f"{pg << 12:08X}" for pg in stray[:8]))
                    if d:
                        res["fail"] += 1
                        print(f"  {tag} FAIL  {_desc(muts)}  ({mo.icount} vs {mc.icount} insns)")
                        for x in d[:a.show]:
                            print("      " + x)
                        if a.save and saved < a.save:
                            p = _save_variant(addr, sp, v, {"base": sp.stem, "seed": a.seed, "case": k, "muts": _desc(muts)})
                            saved += 1
                            print(f"      saved as {p.name} (replay: difftest.py replay {addr} --glob \"{p.name}\")")
                    else:
                        res["pass"] += 1
                        if a.verbose:
                            print(f"  {tag} ok    {_desc(muts)}")
                cov_base |= ctx.get_cov(False)
                cov_all |= ctx.get_cov(True)
                continue

        if use_fast:
            continue

        # ---- Fallback path (IPU-touching samples, base-error formatting, or PS2TR_PY_ONLY=1) ----
        st = load_sample(sp)
        mem = TrackMemory(bytearray(st["ram"]), bytearray(st["spr"]),
                          present=set(st["present"]) if st.get("present") is not None else None)
        attach_hw(mem, st)
        m = _setup(st, mem)
        mem.machine, mem.own = m, (f_lo, f_hi)
        cov = set()
        m.trace = cov
        sp0 = m.gpr[29] & M32
        try:
            m.call(orig_addr, a.max_insns)
        except Exception as e:
            print(f"  {sp.stem}: base original run fails ({type(e).__name__}: {e}); skipped")
            continue
        cov_base |= cov
        cov_all |= cov
        base_sig = (m.icount, m.r(2) & M32, tuple(sorted((k, mem.byte_at(k)) for k in mem.written)))
        slots, wts = _slots(mem.reads, st.get("present"), sp0)
        if not slots and a.verbose:
            print(f"  {sp.stem}: no mutable memory reads: varying argument registers only")
        corpus = [[]]
        for k in range(a.cases):
            if a.time and time.time() - t0 > a.time:
                print(f"  (time cap {a.time}s reached)")
                break
            rng = random.Random(f"{a.seed}:{sp.stem}:{k}")
            parent = corpus[-1] if len(corpus) > 1 and rng.random() < 0.5 else rng.choice(corpus)
            pstate = _apply(st, parent) if parent else st
            muts = parent + _new_muts(pstate, slots, wts, rng, consts)
            if len(muts) == len(parent):
                continue
            v = _apply(st, muts)
            ocov = set()
            mo, memo, vsp0, *_r, eo = run_one(v, orig_addr, None, a.max_insns, trace=ocov)
            stray_o = {pg for pg in memo.missing if not ((vsp0 - 0x10000) >> 12 <= pg <= vsp0 >> 12)}
            if eo or (a.strict and stray_o):
                res["rejected"] += 1
                continue
            new_f = in_f(ocov) - in_f(cov_all)
            if new_f:
                res["new_cov"] += 1
                corpus.append(muts)
                if reach:
                    _try_reach(sp, v, ocov, k, muts)
            cov_all |= ocov
            sig = (mo.icount, mo.r(2) & M32, tuple(sorted((x, memo.byte_at(x)) for x in memo.written)))
            if sig == base_sig:
                res["same"] += 1
            if fcase is not None and k != fcase:
                continue
            mc, memc, _, *_r2, ec = run_one(v, entry, segs, a.max_insns)
            tag = f"{sp.stem}:{k}"
            if ec:
                d = [f"C run: {ec} (orig ran {mo.icount} insns)"]
            else:
                d = compare((mo, memo), (mc, memc), vsp0, ret)
                stray = sorted(pg for pg in memc.missing - memo.missing if not ((vsp0 - 0x10000) >> 12 <= pg <= vsp0 >> 12))
                if stray:
                    d.append("C touched RAM the original never touched: " + ", ".join(f"{pg << 12:08X}" for pg in stray[:8]))
            if d:
                res["fail"] += 1
                print(f"  {tag} FAIL  {_desc(muts)}  ({mo.icount} vs {mc.icount} insns)")
                for x in d[:a.show]:
                    print("      " + x)
                if a.save and saved < a.save:
                    p = _save_variant(addr, sp, v, {"base": sp.stem, "seed": a.seed, "case": k, "muts": _desc(muts)})
                    saved += 1
                    print(f"      saved as {p.name} (replay: difftest.py replay {addr} --glob \"{p.name}\")")
            else:
                res["pass"] += 1
                if a.verbose:
                    print(f"  {tag} ok    {_desc(muts)}{'  +cov' if new_f else ''}")
    n_f = (f_hi - f_lo) // 4
    cb, ca = len(in_f(cov_base)), len(in_f(cov_all))
    verdict = "MISMATCH" if res["fail"] else ("MATCH" if res["pass"] else "UNTESTED")
    print(f"{addr} vary: {verdict} {res}  coverage of the original {f_lo:08X}..{f_hi:08X}: samples {cb}/{n_f} insns, "
          f"with variants {ca}/{n_f}  ({time.time() - t0:.0f}s)")
    if a.uncovered:
        n_miss, runs = _uncovered(in_f(cov_all), f_lo, f_hi)
        if n_miss:
            print("  never executed: " + ", ".join(runs[:a.uncovered]) + (" ..." if len(runs) > a.uncovered else ""))
    return 1 if verdict == "MISMATCH" else 0


def _vary_proc(addr: str, cases: int, tcap: int) -> tuple[str, str, str]:
    import contextlib, io
    buf = io.StringIO()
    ns = argparse.Namespace(
        addr=addr, cases=cases, seed=1, focus="", max=3, glob="s*.json",
        src=None, opt=None, max_insns=2_000_000, time=tcap, show=8,
        save=0, uncovered=12, verbose=False, strict=False, reach="", reach_max=3,
    )
    try:
        with contextlib.redirect_stdout(buf):
            _vary_one(ns, addr.upper())
    except Exception as e:
        buf.write(f"ERROR: {type(e).__name__}: {e}\n")
    out_text = buf.getvalue()
    lines = out_text.strip().splitlines()
    summ = next((ln for ln in reversed(lines) if " vary: " in ln), "")
    m = re.search(r" vary: (MATCH|MISMATCH|UNTESTED)", summ)
    verdict = m.group(1) if m else ("BUILD_ERROR" if "BUILD ERROR" in out_text else "ERROR")
    return addr, verdict, chr(10).join(lines[-40:])


def cmd_varyall(a):
    """`vary` over every function whose replay verdict is MATCH (in parallel): finds the latent bugs the recorded
    samples never reach. Writes work/difftest/_vary_report.json; next_fix.py serves its MISMATCHes after the
    replay queue is empty."""
    from concurrent.futures import ProcessPoolExecutor, as_completed
    rep_p = DT / "_report.json"
    vrep_p = DT / "_vary_report.json"
    report = json.loads(rep_p.read_text()) if rep_p.exists() else {}
    vrep = json.loads(vrep_p.read_text()) if vrep_p.exists() else {}
    addrs = sorted(x for x, v in report.items() if v.get("verdict") == "MATCH")
    if a.only:
        want = {x.strip().upper() for x in a.only.split(",")}
        addrs = [x for x in addrs if x in want]
    if a.changed:  # skip functions already varied since their source last changed
        addrs = [x for x in addrs if vrep.get(x, {}).get("mtime", 0) < names.source_path(x).stat().st_mtime
                 or vrep.get(x, {}).get("verdict") not in ("MATCH", "UNTESTED")]
    print(f"varying {len(addrs)} MATCH functions with {a.jobs} jobs ({a.cases} cases, {a.time}s cap each)", flush=True)
    with ProcessPoolExecutor(a.jobs) as ex:
        futs = {ex.submit(_vary_proc, x, a.cases, a.time): x for x in addrs}
        for i, f in enumerate(as_completed(futs), 1):
            try:
                addr, verdict, out = f.result()
            except Exception as e:
                addr, verdict, out = futs[f], "ERROR", str(e)
            vrep[addr] = {"verdict": verdict, "out": out, "mtime": time.time()}
            if verdict != "MATCH":
                print(f"[{i}/{len(addrs)}] {addr} {verdict}", flush=True)
            if i % 10 == 0:
                vrep_p.write_text(json.dumps(vrep, indent=1))
    vrep_p.write_text(json.dumps(vrep, indent=1))
    from collections import Counter
    print("vary summary:", dict(Counter(v["verdict"] for v in vrep.values())))
    return 0


# ---------------------------------------------------------------- integration replay (RAC1-native: "a frame's worth of code")
# `replay` runs ONE function in C with every callee as original code, so a MATCH says nothing about C calling C:
# argument order between two C functions, stack-frame dependencies (a callee reading its caller's stale stack),
# u64/float register passing. The RAC1-native oracle also runs "a frame's worth of game code" from a
# memory image. `tree` does that here: the whole C build (build_full_elf.py --image-only, linked at TREE_BASE so it
# does not overlap the sample's heap) with 8-byte trampolines at every original entry, run from a recorded sample of
# ADDR, against the original. On a mismatch it prints the first call where the two call sequences part, and
# --bisect swaps C functions back to the original code (no relink) until it names the culprit(s).
TREE_BASE = 0x0A000000


def _tree_image(a) -> dict:
    """Build (incremental, ~15 s) or reuse the interpreter image of the full C build linked at TREE_BASE."""
    name = "img" + ("_only" if a.only_file else "")
    img = ROOT / "work" / "tree" / name
    meta_p = img.with_name(name + ".json")
    stale = a.rebuild or not meta_p.exists()
    if not stale:
        built = json.loads(meta_p.read_text()).get("built", 0)
        from ps2tr import compiler as _cc   # config.toml, headers and the GCC fix passes change every object too
        newest = max([p.stat().st_mtime for _, p in names.all_source_paths()] +
                     [p.stat().st_mtime for p in (ROOT / "include").rglob("*.h")] + [_cc.deps_mtime()])
        stale = newest > built
    if stale:
        cmd = [sys.executable, str(ROOT / "tools" / "build_full_elf.py"), "--base", f"0x{TREE_BASE:08X}", "--image-only", str(img)]
        if a.only_file:
            cmd += ["--only-file", a.only_file]
        print(f"building the C image ({' '.join(cmd[2:])}) ...", flush=True)
        p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
        if "Interpreter image written" not in p.stdout:
            raise RuntimeError((p.stdout + p.stderr)[-3000:])
    meta = json.loads(meta_p.read_text())
    meta["seg_data"] = [(s["vaddr"], (img.parent / s["file"]).read_bytes().ljust(s["memsz"], b"\0")) for s in meta["segs"]]
    meta["path"] = str(meta_p)
    return meta


def _with_text(st: dict) -> dict:
    """The sample plus every page of the original code from the ELF (the C side calls original code the original run
    never fetched; code pages are constant, so this is sound)."""
    base_va, blob, tpages = _text_blob()
    v = dict(st)
    v["ram"] = bytearray(st["ram"])
    present = set(st["present"]) if st.get("present") is not None else None
    if present is not None:
        p0 = base_va >> 12
        for pg in tpages:
            if pg not in present:
                off = (pg - p0) << 12
                v["ram"][pg << 12:(pg + 1) << 12] = blob[off:off + 0x1000]
                present.add(pg)
        v["present"] = present
    return v


class _Namer:
    """pc -> 'func_X+off' (original code) or 'func_X(C)+off' (the C image)."""

    def __init__(self, meta: dict):
        from ps2tr import binary
        import bisect as _b
        self._b = _b
        fs = binary.functions()
        self.o_starts = sorted(fs)
        self.o_end = {s: fs[s].end for s in fs}
        cs = sorted((v, k) for k, v in meta["symbols"].items())
        self.c_starts = [v for v, _ in cs]
        self.c_names = [k for _, k in cs]

    def __call__(self, pc: int) -> str:
        pc &= M32
        if TREE_BASE <= pc < TREE_BASE + 0x01000000:
            i = self._b.bisect_right(self.c_starts, pc) - 1
            return f"{self.c_names[i]}(C)+0x{pc - self.c_starts[i]:X}" if i >= 0 else f"{pc:08X}"
        i = self._b.bisect_right(self.o_starts, pc) - 1
        if i >= 0 and pc < self.o_end[self.o_starts[i]]:
            return f"func_{self.o_starts[i]:08X}+0x{pc - self.o_starts[i]:X}"
        return f"{pc:08X}"


class _Tracer:
    """m.trace: the ordered function entries (callee, a0-a3, call site) and a ring of the last pcs (hang location)."""

    def __init__(self, entries: dict, m, sp0: int, ring: int = 4096):
        from collections import deque
        self.entries, self.m, self.sp0 = entries, m, sp0
        self.events: list[tuple] = []
        self.ring = deque(maxlen=ring)
        self.p1 = self.p2 = 0
        self.n = 0
        self.last_n = -100

    def _arg(self, v: int):
        v &= M32
        return "<stk>" if self.sp0 - 0x80000 <= v < self.sp0 + 0x1000 else v

    def add(self, pc: int):
        e = self.entries.get(pc)
        if e is not None:
            x, kind = e
            # a trampoline hop into the same function within a few insns: one call
            if not (self.events and self.events[-1][0] == x and self.n - self.last_n < 24):
                args = tuple(self._arg(self.m.gpr[r]) for r in (4, 5, 6, 7)) if kind == "e" else None
                self.events.append((x, args, self.p2))
            self.last_n = self.n
        self.ring.append(pc)
        self.p2, self.p1 = self.p1, pc
        self.n += 1


def _patch_j(segs: dict, addr: int, target: int) -> bool:
    for va, buf in segs.items():
        if va <= addr < va + len(buf) - 8:
            struct.pack_into("<II", buf, addr - va, 0x08000000 | ((target >> 2) & 0x03FFFFFF), 0)
            return True
    return False


def _tree_entries(meta: dict) -> dict:
    from ps2tr import binary
    ent = {s: (f"{s:08X}", "e") for s in binary.functions()}
    for name, va in meta["symbols"].items():
        m = re.match(r"func_([0-9A-Fa-f]{8})(.*)$", name)
        if m:
            ent[va] = (m.group(1).upper(), "e" if not m.group(2) else "n")
    return ent


def _tree_run(st: dict, entry: int, meta: dict | None, revert: set, entries: dict, max_insns: int):
    """One run from the sample: meta None = the original program; else the C image with trampolines, minus `revert`
    (functions sent back to their original code: the C entry jumps to the original)."""
    mem = Memory(bytearray(st["ram"]), bytearray(st["spr"]),
                 present=set(st["present"]) if st.get("present") is not None else None)
    if meta is not None:
        segs = {va: bytearray(data) for va, data in meta["seg_data"]}
        for x in revert:
            orig = int(x, 16)
            new = meta["funcs"].get(x)
            if new is not None:
                _patch_j(segs, new, orig)
        for va, buf in segs.items():
            mem.add_shared(va, buf)
        lo, hi = _text_range()
        for x, new in meta["funcs"].items():
            o = int(x, 16)
            if x not in revert and lo <= o < hi:
                mem.ram[o:o + 8] = struct.pack("<II", 0x08000000 | ((new >> 2) & 0x03FFFFFF), 0)
    attach_hw(mem, st)
    m = _setup(st, mem)
    sp0 = m.gpr[29] & M32
    tr = _Tracer(entries, m, sp0)
    m.trace = tr
    err = None
    try:
        m.call(entry, max_insns)
    except Exception as e:  # Unsupported / Budget / wild pointer
        err = f"{type(e).__name__}: {e}"
    return m, mem, sp0, tr, err


def _neutralize_code_ptrs(memo, memc) -> int:
    """Words where the C run stored a C-image address and the original an original-code address (a leaked $ra or a
    stale saved register copied out of a stack frame): inherent to relocation, not a bug. Make them equal."""
    lo, hi = _text_range()
    n = 0
    words = {k & ~3 for k in (memo.written | memc.written)}
    for w in sorted(words):
        if w >= 0x02000000:
            continue
        ov = int.from_bytes(bytes(memo.byte_at(w + i) for i in range(4)), "little")
        cv = int.from_bytes(bytes(memc.byte_at(w + i) for i in range(4)), "little")
        if ov != cv and TREE_BASE <= cv < TREE_BASE + 0x01000000 and lo <= ov < hi:
            memc.ram[w:w + 4] = ov.to_bytes(4, "little")
            n += 1
    return n


_NARGS: dict[str, int | None] = {}


def _int_args(x: str) -> int | None:
    """How many of a0..a3 func_x really takes, from its C definition (EABI: int/pointer params fill a0..a3 in order,
    floats go to $f12..); None = unknown (no candidate). A (void) callee's a0 is a leftover, never compared."""
    if x not in _NARGS:
        n = None
        src = names.source_path(x)
        if src.exists():
            t = re.sub(r"/\*.*?\*/|//[^\n]*", " ", names.read_canonical(src), flags=re.S)
            m = re.search(r"\bfunc_" + x + r"\s*\(([^;{)]*)\)\s*\{", t, re.I)
            if m:
                ps = [q.strip() for q in m.group(1).split(",") if q.strip() and q.strip() != "void"]
                n = min(4, sum(1 for q in ps if "*" in q or not re.search(r"\b(f32|float|double)\b", q)))
        _NARGS[x] = n
    return _NARGS[x]


def _first_divergence(eo: list, ec: list, ignore: set) -> int | None:
    eo = [e for e in eo if e[0] not in ignore]
    ec = [e for e in ec if e[0] not in ignore]
    for i in range(min(len(eo), len(ec))):
        (xo, ao, _), (xc, ac, _) = eo[i], ec[i]
        if xo != xc:
            return i
        n = _int_args(xo)
        if ao is not None and ac is not None and n and ao[:n] != ac[:n]:
            return i
    return None if len(eo) == len(ec) else min(len(eo), len(ec))


def _fmt_ev(e, namer) -> str:
    x, args, site = e
    n = _int_args(x)
    a = "?" if args is None else ", ".join("<stk>" if v == "<stk>" else f"{v:X}" for v in args[:4 if n is None else n])
    return f"func_{x}({a}) from {namer(site)}"


def _tree_compare(st, addr, meta, revert, entries, a, namer, show: bool):
    """-> (diffs, orig run, C run). diffs empty = the C program behaves as the original from this sample."""
    ro = _tree_run(st, int(addr, 16), None, set(), entries, a.max_insns)
    if ro[4]:
        return None, ro, None
    rc = _tree_run(st, int(addr, 16), meta, revert, entries, a.max_insns)
    mo, memo, sp0, tro, _ = ro
    mc, memc, _, trc, ec = rc
    diffs = []
    if ec:
        diffs.append(f"C run: {ec}")
        if "budget" in ec.lower():  # where it loops (ORACLE_STACK-style): the hottest functions of the last pcs
            from collections import Counter
            hot = Counter(namer(pc).split("+")[0] for pc in trc.ring).most_common(4)
            diffs.append("  looping in: " + ", ".join(f"{n} ({c})" for n, c in hot))
            diffs.append("  last calls: " + " | ".join(_fmt_ev(e, namer) for e in trc.events[-6:]))
    else:
        art = _neutralize_code_ptrs(memo, memc)
        diffs = compare((mo, memo), (mc, memc), sp0, return_kind(names.source_path(addr), addr))
        stray = sorted(pg for pg in memc.missing - memo.missing if not ((sp0 - 0x80000) >> 12 <= pg <= sp0 >> 12))
        if stray:
            diffs.append("C touched RAM the original never touched: " + ", ".join(f"{pg << 12:08X}" for pg in stray[:8]))
        if show and art:
            print(f"      ({art} leaked code-address words ignored)")
    if diffs:
        ign = {x.strip().upper() for x in a.ignore.split(",") if x.strip()}
        i = _first_divergence(tro.events, trc.events, ign)
        if i is not None:
            eo = [e for e in tro.events if e[0] not in ign]
            ecl = [e for e in trc.events if e[0] not in ign]
            diffs.append(f"first call divergence at call #{i} of {len(eo)} (C made {len(ecl)} calls):")
            diffs.append("    orig: " + (_fmt_ev(eo[i], namer) if i < len(eo) else "<returned>"))
            diffs.append("    C   : " + (_fmt_ev(ecl[i], namer) if i < len(ecl) else "<returned>"))
            for j in range(max(0, i - 4), i):
                diffs.append(f"    before #{j}: " + _fmt_ev(eo[j], namer))
    return diffs, ro, rc


def cmd_tree(a):
    addr = a.addr.upper()
    samples = sorted((DT / addr).glob(a.glob))[: a.max]
    if not samples:
        print(f"{addr}: no samples (run: difftest.py record {addr})")
        return 2
    try:
        meta = _tree_image(a)
    except RuntimeError as e:
        print(f"image build failed:\n{e}")
        return 3
    entries = _tree_entries(meta)
    namer = _Namer(meta)
    revert = {x.strip().upper() for x in a.orig.split(",") if x.strip()}
    print(f"{addr} tree [image @0x{meta['base']:08X}, {len(meta['funcs'])} C funcs"
          f"{', reverted: ' + ','.join(sorted(revert)) if revert else ''}]: {len(samples)} samples", flush=True)
    res = {"pass": 0, "fail": 0, "skip": 0}
    failing = []
    for sp in samples:
        st = _with_text(load_sample(sp))
        t0 = time.time()
        diffs, ro, rc = _tree_compare(st, addr, meta, revert, entries, a, namer, True)
        if diffs is None:
            res["skip"] += 1
            print(f"  {sp.stem}: SKIP original run: {ro[4]}")
            continue
        mo, memo, _, tro, _ = ro
        mc = rc[0]
        if diffs:
            res["fail"] += 1
            failing.append((sp, st))
            print(f"  {sp.stem}: FAIL ({mo.icount} vs {mc.icount} insns, {len(tro.events)} calls, {time.time() - t0:.0f}s)")
            for x in diffs[:a.show]:
                print("      " + x)
        else:
            res["pass"] += 1
            print(f"  {sp.stem}: ok ({mo.icount} vs {mc.icount} insns, {len(memo.written)} bytes written, "
                  f"{len(tro.events)} calls, {time.time() - t0:.0f}s)")
    verdict = "MATCH" if res["fail"] == 0 and res["pass"] > 0 else ("MISMATCH" if res["fail"] else "UNTESTED")
    print(f"{addr} tree: {verdict} {res}", flush=True)
    if verdict == "MISMATCH" and a.bisect:
        _tree_bisect(addr, failing[0], meta, revert, entries, a, namer)
    return 0 if verdict == "MATCH" else 1


def _tree_bisect(addr, failing, meta, revert0, entries, a, namer):
    """Send C functions back to the original code until the tree matches: names the culprit(s), no relink."""
    sp, st = failing
    _d, ro, rc = _tree_compare(st, addr, meta, revert0, entries, a, namer, False)
    order, seen = [], set()
    for x, _args, _site in rc[3].events:  # executed C functions, in first-call order
        if x in meta["funcs"] and x not in seen and x not in revert0:
            seen.add(x)
            order.append(x)
    print(f"bisect on {sp.stem}: {len(order)} C functions executed", flush=True)
    runs = [0]

    def fails(rev: set) -> bool:
        runs[0] += 1
        d, *_ = _tree_compare(st, addr, meta, revert0 | rev, entries, a, namer, False)
        return bool(d)

    fixed: set = set()
    culprits = []
    for _round in range(a.max_culprits):
        if not fails(fixed):
            break
        rem = [x for x in order if x not in fixed]
        if fails(fixed | set(rem)):
            print("  still differs with every executed C function sent back to the original: the cause is outside "
                  "them (an unexecuted path, a data/heap layout effect, or a tool limit)")
            break
        lo, hi = 0, len(rem)  # keep rem[:hi] in C -> fails; keep rem[:lo] -> passes
        while hi - lo > 1:
            mid = (lo + hi) // 2
            if fails(fixed | set(rem[mid:])):
                hi = mid
            else:
                lo = mid
            print(f"  ... {hi - lo} left ({runs[0]} runs)", flush=True)
        c = rem[hi - 1]
        culprits.append(c)
        fixed.add(c)
        print(f"  CULPRIT func_{c} (needs func_{', func_'.join(rem[:hi - 1][-3:]) or '-'} in C before it; {runs[0]} runs)",
              flush=True)
    if culprits:
        print(f"{addr} tree bisect: culprits {', '.join(culprits)} -> difftest.py replay/vary each; "
              f"`tree {addr} --orig {','.join(culprits)}` should MATCH")


def cmd_status(a):
    for d in sorted(DT.glob("*")):
        if d.is_dir():
            print(d.name, len(list(d.glob("s*.json"))))
    return 0


def main() -> int:
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    r = sub.add_parser("record"); r.add_argument("funcs"); r.add_argument("--samples", type=int, default=5)
    r.add_argument("--seconds", type=int, default=60)
    r.add_argument("--max-insns", type=int, default=3_000_000)
    p = sub.add_parser("replay"); p.add_argument("addr"); p.add_argument("--src"); p.add_argument("--opt")
    p.add_argument("--max", type=int, default=50); p.add_argument("--max-insns", type=int, default=3_000_000)
    p.add_argument("--show", type=int, default=8)
    p.add_argument("--glob", default="s*.json", help="sample files (x*.json = static-image smoke samples)")
    sub.add_parser("status")
    ra = sub.add_parser("replayall"); ra.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 4) - 2))
    ra.add_argument("--only", default=""); ra.add_argument("--changed", action="store_true")
    v = sub.add_parser("vary", help="RAC1-style oracle cases: vary the state the original reads, compare orig vs C")
    v.add_argument("addr", help="ADDR or ADDR,ADDR,...")
    v.add_argument("--cases", type=int, default=20, help="variants per sample")
    v.add_argument("--seed", type=int, default=1, help="another seed = other cases (like ORACLE_SEED)")
    v.add_argument("--focus", default="", help="SAMPLE[:CASE] e.g. s001:7 - rerun one sample / one case (ORACLE_FOCUS)")
    v.add_argument("--max", type=int, default=5, help="base samples used")
    v.add_argument("--glob", default="s*.json")
    v.add_argument("--src"); v.add_argument("--opt")
    v.add_argument("--max-insns", type=int, default=2_000_000)
    v.add_argument("--time", type=int, default=600, help="stop generating cases after this many seconds (0 = no cap)")
    v.add_argument("--show", type=int, default=8)
    v.add_argument("--save", type=int, default=0, help="save up to N failing variants as vNNN samples")
    v.add_argument("--uncovered", type=int, default=12, help="print up to N never-executed ranges of the original")
    v.add_argument("--reach", default="", help="comma list of callee addresses: save (up to --reach-max each) variants whose "
                   "ORIGINAL run executes them as vNNN samples of ADDR (then: work/_harvest_v.py --from=ADDR)")
    v.add_argument("--reach-max", type=int, default=3)
    v.add_argument("--verbose", action="store_true")
    v.add_argument("--strict", action="store_true", help="also reject cases where the original reads RAM the sample lacks")
    va = sub.add_parser("varyall", help="vary every replay-MATCH function in parallel -> _vary_report.json")
    va.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 4) - 2))
    va.add_argument("--cases", type=int, default=12); va.add_argument("--time", type=int, default=60)
    va.add_argument("--only", default=""); va.add_argument("--changed", action="store_true")
    t = sub.add_parser("tree", help="integration replay: the WHOLE C build (C callees too) from samples of ADDR vs the "
                                    "original; first call divergence; --bisect names the culprit C function(s)")
    t.add_argument("addr")
    t.add_argument("--max", type=int, default=3); t.add_argument("--glob", default="s*.json")
    t.add_argument("--max-insns", type=int, default=100_000_000)
    t.add_argument("--show", type=int, default=16)
    t.add_argument("--orig", default="", help="comma list of functions kept as ORIGINAL code in the C run")
    t.add_argument("--ignore", default="", help="comma list of functions left out of the call-sequence comparison")
    t.add_argument("--bisect", action="store_true", help="on a mismatch, send C functions back to original code "
                                                          "until it matches (names the culprits)")
    t.add_argument("--max-culprits", type=int, default=3)
    t.add_argument("--rebuild", action="store_true", help="relink the image even if no candidate.c changed")
    t.add_argument("--only-file", default="", help="build_full_elf.py --only-file: C only for these functions")
    a = ap.parse_args()
    return {"record": cmd_record, "replay": cmd_replay, "status": cmd_status, "replayall": cmd_replayall,
            "vary": cmd_vary, "varyall": cmd_varyall, "tree": cmd_tree}[a.cmd](a)


if __name__ == "__main__":
    sys.exit(main())
