"""Behavioural equivalence test inside a live PCSX2 (ground truth R5900).

For each input vector we run the ORIGINAL function (already in game RAM) and the CANDIDATE (compiled C,
linked at a scratch address and injected into RAM) from the same register/memory state, then compare
v0/v1/f0, callee-saved registers and the scratch data buffer.

Safety model: the emulator must be paused at a safe user-mode point (or set `park_pc`). GPR/FPR/PC are
restored afterwards; HI/LO, VU and memory outside the scratch area are NOT. Reload a savestate if you
want to keep playing. Only functions without calls are tested unless `allow_calls = true`.
"""
import random
import re
import struct
from dataclasses import dataclass, field

from . import compiler, load_config
from .binary import Func, callees, original_insns
from .pcsx2 import PCSX2, PCSX2Error

GPR, FPR = 0, 2
A0, SP, GP, RA = 4, 29, 28, 31
S_REGS = list(range(16, 24)) + [30]   # s0-s7, fp
CODE_SLOT = 0x10000
BUF_OFF, BUF_SIZE = 0x100000, 0x1000
STACK_TOP_OFF = 0x120000
M32 = 0xFFFFFFFF


@dataclass
class Result:
    status: str                 # pass | fail | skipped | inconclusive
    detail: str = ""
    n_ok: int = 0
    n_total: int = 0
    mismatches: list = field(default_factory=list)


def eligible(fn: Func, cfg: dict) -> str | None:
    """Return reason string if the function must be skipped, else None."""
    if any((i.word >> 26) == 3 or (i.word & 0xFC00003F) == 9 for i in original_insns(fn)):  # jal / jalr
        if not cfg.get("allow_calls", False):
            return "has calls (set pcsx2.allow_calls=true to test anyway)"
    if any(i.mnemonic == ".word" for i in original_insns(fn)):
        pass  # R5900-only ops are fine: the emulator executes them natively
    return None


def ret_kind(src: str, key: str) -> str:
    m = re.search(rf"^\s*((?:unsigned\s+|signed\s+|const\s+)*[A-Za-z_]\w*)[ \t\*]+func_{key}\s*\(", src, re.M)
    t = m.group(1).replace("unsigned ", "u").replace("signed ", "s").strip() if m else "s32"
    if t == "void":
        return "void"
    if t in ("f32", "float"):
        return "f32"
    if t in ("u64", "s64", "long long", "ulonglong"):
        return "i64"
    if t in ("u8", "s8", "char", "uchar"):
        return "i8"
    if t in ("u16", "s16", "short", "ushort"):
        return "i16"
    return "i32"


def _make_buffer(rng: random.Random, base: int) -> bytes:
    words = []
    for i in range(BUF_SIZE // 4):
        r = rng.random()
        if r < 0.35:
            words.append(base + (rng.randrange(0, BUF_SIZE // 4) * 4) & ~3)   # pointer into buffer
        elif r < 0.7:
            words.append(rng.randrange(0, 64))
        else:
            words.append(rng.getrandbits(32))
    return struct.pack(f"<{len(words)}I", *words)


def _make_vector(rng: random.Random, base: int) -> dict:
    args = []
    for _ in range(4):
        k = rng.random()
        if k < 0.35:
            args.append(base + rng.randrange(0, 0x400) * 4)
        elif k < 0.7:
            args.append(rng.randrange(0, 40))
        elif k < 0.8:
            args.append(rng.choice([0, 1, M32, 0x7FFFFFFF, 0x80000000]))
        else:
            args.append(rng.getrandbits(32))
    return {"args": args,
            "fargs": [struct.unpack("<I", struct.pack("<f", rng.uniform(-100, 100)))[0] for _ in range(2)],
            "buf": _make_buffer(rng, base)}


def _run_once(pc: PCSX2, entry: int, sentinel: int, vec: dict, base_buf: int, gp: int, stack_top: int,
              timeout: float) -> dict | None:
    pc.write(base_buf, vec["buf"])
    for i, a in enumerate(vec["args"]):
        pc.write_reg(GPR, A0 + i, a)
    for i, fa in enumerate(vec["fargs"]):
        pc.write_reg(FPR, 12 + i, fa)
    pc.write_reg(GPR, SP, stack_top)
    pc.write_reg(GPR, GP, gp)
    pc.write_reg(GPR, RA, sentinel)
    pc.bp_set(sentinel)
    pc.set_pc(entry)
    pc.resume()
    ok = pc.wait_paused(timeout) and pc.pc() == sentinel
    pc.bp_remove(sentinel)
    if not ok:
        pc.pause()
        return None
    g, f = pc.regs(GPR), pc.regs(FPR)
    return {"v0": g[2] & 0xFFFFFFFFFFFFFFFF, "v1": g[3] & 0xFFFFFFFFFFFFFFFF, "f0": f[0] & M32,
            "sregs": [g[i] & 0xFFFFFFFF for i in S_REGS], "sp": g[SP] & M32,
            "buf": pc.read(base_buf, BUF_SIZE)}


def _cmp(kind: str, o: dict, c: dict) -> list[str]:
    bad = []
    if kind == "i32" and (o["v0"] & M32) != (c["v0"] & M32): bad.append("v0")
    if kind == "i16" and (o["v0"] & 0xFFFF) != (c["v0"] & 0xFFFF): bad.append("v0(16)")
    if kind == "i8" and (o["v0"] & 0xFF) != (c["v0"] & 0xFF): bad.append("v0(8)")
    if kind == "i64" and (o["v0"], ) != (c["v0"], ): bad.append("v0(64)")
    if kind == "f32" and o["f0"] != c["f0"]: bad.append("f0")
    if o["buf"] != c["buf"]:
        first = next(i for i in range(BUF_SIZE) if o["buf"][i] != c["buf"][i])
        bad.append(f"buffer[+0x{first & ~3:X}] orig={o['buf'][first & ~3:(first & ~3) + 4].hex()} cand={c['buf'][first & ~3:(first & ~3) + 4].hex()}")
    if o["sregs"] != c["sregs"] and c["sregs"] != o["sregs"]:
        bad.append("callee-saved regs differ")
    if o["sp"] != c["sp"]:
        bad.append("sp differs")
    return bad


def test_function(fn: Func, src_path, opt: str, workdir, slot: int = 0, seed: int = 1234) -> Result:
    cfg = load_config().get("pcsx2", {})
    why = eligible(fn, cfg)
    if why:
        return Result("skipped", why)
    base = int(str(cfg["scratch_base"]), 0)
    code_addr = base + (slot % 16) * CODE_SLOT
    sentinel = code_addr + CODE_SLOT - 16
    buf_addr, stack_top = base + BUF_OFF, base + STACK_TOP_OFF
    name = f"func_{fn.key}"
    src = src_path.read_text("utf-8")
    kind = ret_kind(src, fn.key)

    r = compiler.build(src_path, name, code_addr, opt, workdir, tag_extra="_emu")
    if not r.ok:
        return Result("inconclusive", f"scratch build failed: {r.log[:300]}")
    pc = None
    phase = "connect"
    try:
        pc = PCSX2(cfg.get("host", "127.0.0.1"), int(cfg.get("port", 21512)))
    except OSError as e:
        return Result("skipped", f"PCSX2 DebugServer not reachable ({e})")
    try:
        phase = "setup"
        if not pc.is_paused():
            pc.pause()
        saved_pc = pc.pc()
        if cfg.get("park_pc"):
            pp = int(str(cfg["park_pc"]), 0)
            pc.bp_set(pp); pc.resume()
            if not pc.wait_paused(10) or pc.pc() != pp:
                pc.bp_remove(pp); pc.pause()
                return Result("inconclusive", "park_pc not reached")
            pc.bp_remove(pp)
            saved_pc = pp
        saved_g, saved_f = pc.regs(GPR), pc.regs(FPR)
        for vaddr, data in r.segments:
            if not (code_addr <= vaddr < code_addr + CODE_SLOT - 16) or vaddr + len(data) > sentinel:
                return Result("inconclusive", f"image segment 0x{vaddr:X} outside scratch slot")
            pc.write(vaddr, data)
        pc.write(sentinel, b"\x00" * 16)

        rng = random.Random(seed)
        n = int(cfg.get("vectors", 8))
        timeout = float(cfg.get("timeout", 3.0))
        res = Result("pass", n_total=n)
        for vi in range(n):
            vec = _make_vector(rng, buf_addr)
            phase = "original"
            o = _run_once(pc, fn.start, sentinel, vec, buf_addr, int(str(cfg.get("gp", "0x1F16F0")), 0), stack_top, timeout)
            phase = "candidate"
            c = _run_once(pc, r.symbol_addr, sentinel, vec, buf_addr, int(str(cfg.get("gp", "0x1F16F0")), 0), stack_top, timeout)
            if o is None:
                res.n_total -= 1
                res.detail = "original did not return (bad inputs/needs game state)"
                continue
            if c is None:
                res.status = "fail"
                res.mismatches.append(f"vec{vi} args={[hex(a) for a in vec['args']]}: candidate did not return (hang/crash)")
                continue
            bad = _cmp(kind, o, c)
            if bad:
                res.status = "fail"
                res.mismatches.append(f"vec{vi} args={[hex(a) for a in vec['args']]} fargs={[hex(a) for a in vec['fargs']]}: "
                                      f"{', '.join(bad)}; orig v0=0x{o['v0'] & M32:X} cand v0=0x{c['v0'] & M32:X}")
            else:
                res.n_ok += 1
        if res.n_total == 0:
            res.status = "inconclusive"
        phase = "restore"
        # restore context
        for i in range(32):
            pc.write_reg(GPR, i, saved_g[i])
            pc.write_reg(FPR, i, saved_f[i])
        pc.set_pc(saved_pc)
        return res
    except (PCSX2Error, OSError) as e:
        pc.close()
        pc = None
        relaunched = False
        if cfg.get("auto_launch", True):
            try:
                from . import emulator
                print(f"[behavior] PCSX2 crashed/hung during {phase} on func_{fn.key} ({e}); relaunching...", flush=True)
                emulator.relaunch()
                relaunched = True
            except Exception as re_err:
                return Result("crashed" if phase == "original" else "inconclusive",
                              f"PCSX2 {phase} crash ({e}); relaunch failed: {re_err}")
        suffix = " (PCSX2 relaunched)" if relaunched else ""
        if phase == "original":
            return Result("crashed", f"original crashed/hung PCSX2 ({e}){suffix}")
        if phase == "candidate":
            return Result("fail", f"candidate crashed/hung PCSX2 ({e}){suffix}",
                          mismatches=[f"candidate crashed/hung PCSX2 during execution ({e})"])
        return Result("inconclusive", f"PCSX2 error during {phase}: {e}{suffix}")
    finally:
        if pc is not None:
            pc.close()
