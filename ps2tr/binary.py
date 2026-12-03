"""Original-binary access: ELF loading, function table, disassembly (capstone)."""
import csv
import struct
import threading
from dataclasses import dataclass
from functools import lru_cache

from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_LITTLE_ENDIAN
from elftools.elf.elffile import ELFFile

from . import load_config


@dataclass(frozen=True)
class Insn:
    addr: int
    word: int
    mnemonic: str
    ops: str

    def text(self) -> str:
        return f"{self.mnemonic} {self.ops}".strip()


class Image:
    """Loaded PT_LOAD segments of the original ELF."""

    def __init__(self, path):
        self.segs = []  # (vaddr, bytes)
        with open(path, "rb") as f:
            elf = ELFFile(f)
            self.entry = elf.header.e_entry
            for seg in elf.iter_segments():
                if seg.header.p_type == "PT_LOAD":
                    data = seg.data().ljust(seg.header.p_memsz, b"\0")
                    self.segs.append((seg.header.p_vaddr, data))

    def read(self, addr: int, size: int) -> bytes:
        for base, data in self.segs:
            if base <= addr and addr + size <= base + len(data):
                return data[addr - base: addr - base + size]
        raise ValueError(f"address 0x{addr:08X}+{size} not mapped")


_tls = threading.local()


def _disasm_engine() -> Cs:
    md = getattr(_tls, "md", None)
    if md is None:
        md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 | CS_MODE_LITTLE_ENDIAN)
        md.detail = False
        md.skipdata = True  # unknown (e.g. R5900 MMI/COP2) -> ".byte"; we handle as .word below
        _tls.md = md
    return md


def disasm(code: bytes, base: int) -> list[Insn]:
    """Disassemble word-by-word so unknown R5900 opcodes become `.word 0x...`."""
    md = _disasm_engine()
    out = []
    for off in range(0, len(code) - len(code) % 4, 4):
        w = struct.unpack_from("<I", code, off)[0]
        a = base + off
        ins = next(md.disasm(code[off:off + 4], a), None)
        if ins is None:
            out.append(Insn(a, w, ".word", f"0x{w:08x}"))
        else:
            out.append(Insn(a, w, ins.mnemonic, ins.op_str))
    return out


@dataclass(frozen=True)
class Func:
    name: str
    start: int
    end: int

    @property
    def size(self):
        return self.end - self.start

    @property
    def key(self):
        return f"{self.start:08X}"


@lru_cache(maxsize=1)
def image() -> Image:
    return Image(load_config()["inputs"]["elf"])


@lru_cache(maxsize=1)
def functions() -> dict[int, Func]:
    """addr -> Func. Nested entry labels (e.g. entry_00100018) are ignored."""
    res = {}
    with open(load_config()["inputs"]["functions_csv"], newline="") as f:
        for r in csv.DictReader(f):
            s, e = int(r["Start"], 16), int(r["End"], 16)
            if r["Name"].startswith(("entry_", "LAB_", "caseD_", "switchD_")) or r["Name"] == "default":
                continue  # executable labels / switch cases, not real functions
            if e > s:
                res[s] = Func(r["Name"], s, e)
    return res


def original_code(fn: Func) -> bytes:
    return image().read(fn.start, fn.size)


@lru_cache(maxsize=None)
def _original_insns_cached(fn: Func) -> tuple[Insn, ...]:
    return tuple(disasm(original_code(fn), fn.start))


def original_insns(fn: Func) -> list[Insn]:
    return list(_original_insns_cached(fn))


@lru_cache(maxsize=None)
def _callees_cached(fn: Func) -> tuple[int, ...]:
    t = []
    for i in _original_insns_cached(fn):
        if (i.word >> 26) == 3:  # jal
            tgt = ((i.addr + 4) & 0xF0000000) | ((i.word & 0x03FFFFFF) << 2)
            t.append(tgt)
    return tuple(t)


def callees(fn: Func) -> list[int]:
    """Direct jal targets of a function."""
    return list(_callees_cached(fn))
