"""Relocatable MIPS R5900 function signatures and cross-binary symbol matching.

Extracts address-independent instruction fingerprints from a reference PS2 ELF +
symbol map (`symbols/function_map.csv`, `symbols/data_map.csv`) so that symbol names,
module assignments, and global data addresses can be ported to:
  * another region/version of the same game (e.g. NTSC SLUS -> PAL SLES / JP SLPS),
  * another PS2 game sharing PS2 SDK libraries (`libgraph`, `libmpeg`, `libipu`,
    `libdma`, `libc`, `crt0`, ...) or engine code.

Matching pipeline:
  1. Exact relocatable signature match (`sig_hash`) on unique functions.
  2. Iterative call-graph disambiguation & propagation (resolves colliding tiny
     wrappers/thunks and matches functions at identical call sites of matched callers).
  3. Structural / fuzzy matching (`opcode_hash` + masked-instruction similarity +
     call-graph neighbor bonus) for slightly modified functions across versions.
  4. Global data address porting (`data_map.csv`) via majority vote on `$gp`-relative
     and `lui+lo16` references inside matched functions.
"""
from __future__ import annotations

import csv
import hashlib
import json
import struct
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from difflib import SequenceMatcher
from pathlib import Path
from typing import Iterable

from elftools.elf.elffile import ELFFile

from . import ROOT, binary, load_config, names

SCHEMA_VERSION = 1

# I-type opcodes whose `rs` is a base register and `imm16` is a signed byte offset.
_SIGNED_OFFSET_OPS = frozenset({
    8, 9, 24, 25,                          # addi, addiu, daddi, daddiu
    30, 31,                                # lq, sq
    32, 33, 34, 35, 36, 37, 38, 39,        # lb, lh, lwl, lw, lbu, lhu, lwr, lwu
    40, 41, 42, 43, 44, 45, 46,            # sb, sh, swl, sw, sdl, sdr, swr
    49, 54, 55, 57, 62, 63,                # lwc1, lqc2, ld, swc1, sqc2, sd
})

# Caller-saved GPRs in R5900 EABI (invalidated across jal/jalr for LUI tracking).
_CALLER_SAVED_GPRS = frozenset(range(1, 16)) | frozenset({24, 25, 31})

# Default PS2 EE user RAM range (32 MiB) plus uncached alias (0x20100000..0x22000000).
DEFAULT_RAM_RANGES = ((0x00100000, 0x02000000), (0x20100000, 0x22000000))


def _sx16(v: int) -> int:
    return v - 0x10000 if (v & 0x8000) else v


def _in_ram_ranges(addr: int, ram_ranges: tuple[tuple[int, int], ...]) -> bool:
    for lo, hi in ram_ranges:
        if lo <= addr < hi:
            return True
    return False


def _hi16_in_ram_ranges(hi16: int, ram_ranges: tuple[tuple[int, int], ...]) -> bool:
    base = hi16 << 16
    for lo, hi in ram_ranges:
        # Signed lo16 can add [-0x8000, +0x7FFF], so hi16 may be +1 above hi-1 or == lo>>16.
        if (lo - 0x8000) <= base <= (hi + 0x8000):
            return True
    return False


def _written_gpr(w: int) -> int | None:
    """Return the GPR (1..31) written by instruction `w`, or None."""
    op = (w >> 26) & 0x3F
    rs = (w >> 21) & 0x1F
    rt = (w >> 16) & 0x1F
    rd = (w >> 11) & 0x1F
    fn = w & 0x3F
    reg = 0
    if op == 0:
        if fn in (8, 12, 13, 15, 17, 19, 41):
            reg = 0
        else:
            reg = rd
    elif op == 1:
        if rt in (16, 17, 18, 19):
            reg = 31
    elif op == 3:
        reg = 31
    elif 8 <= op <= 15 or op in (24, 25, 26, 27, 30, 32, 33, 34, 35, 36, 37, 38, 39, 55):
        reg = rt
    elif op == 16 and rs == 0:
        reg = rt
    elif op == 17 and rs in (0, 2):
        reg = rt
    elif op == 18 and not (rs & 0x10) and rs in (1, 2):
        reg = rt
    elif op == 28:
        if fn not in (17, 19):
            reg = rd
    return reg if reg != 0 else None


def _opcode_token(w: int) -> int:
    """Compact register- and immediate-agnostic opcode token (24-bit int)."""
    op = (w >> 26) & 0x3F
    rs = (w >> 21) & 0x1F
    rt = (w >> 16) & 0x1F
    sa = (w >> 6) & 0x1F
    fn = w & 0x3F
    if op == 0:
        return (0 << 16) | fn
    if op == 1:
        return (1 << 16) | rt
    if op in (16, 17, 18):
        if rs >= 16:
            return (op << 16) | (rs << 8) | fn
        return (op << 16) | (rs << 8)
    if op == 28:
        if fn in (8, 9, 40, 41):
            return (28 << 16) | (fn << 8) | sa
        return (28 << 16) | (fn << 8)
    return op << 16


@dataclass
class MaskedFunc:
    """Relocatable fingerprint of a single MIPS R5900 function."""
    start: int
    size: int
    words: list[int]                    # masked 32-bit instruction words (word & mask)
    masks: list[int]                    # 32-bit mask per instruction
    opcodes: list[int]                  # register-agnostic opcode tokens
    sig_hash: str                       # 16-hex-char SHA-256 of (masked_word, mask)
    opcode_hash: str                    # 16-hex-char SHA-256 of opcode tokens
    callees: list[tuple[int, int]]      # [(insn_idx, target_addr), ...] for jal & tail j
    data_refs: list[tuple[int, str, int]]  # [(insn_idx, "gp"|"abs", offset_or_addr), ...]

    @property
    def insn_count(self) -> int:
        return len(self.words)

    def sparse_masks(self) -> list[list]:
        """Only non-0xFFFFFFFF masks as [[insn_idx, mask_hex], ...]."""
        return [[i, f"{m:08X}"] for i, m in enumerate(self.masks) if m != 0xFFFFFFFF]

    def words_hex(self) -> str:
        """Concatenated 8-char big-endian hex per masked word."""
        return "".join(f"{w:08X}" for w in self.words)

    def pattern_str(self, max_insns: int | None = None) -> str:
        """Human- and scanner-friendly masked word pattern (e.g. '0C00???? 27BDFFE0 ...')."""
        limit = len(self.words) if max_insns is None else min(len(self.words), max_insns)
        parts = []
        for i in range(limit):
            w, m = self.words[i], self.masks[i]
            if m == 0xFFFFFFFF:
                parts.append(f"{w:08X}")
            else:
                chars = []
                for shift in range(28, -1, -4):
                    nibble_m = (m >> shift) & 0xF
                    if nibble_m == 0xF:
                        chars.append(f"{(w >> shift) & 0xF:X}")
                    elif nibble_m == 0:
                        chars.append("?")
                    else:
                        chars.append("*")
                parts.append("".join(chars))
        return " ".join(parts)


def mask_function(
    code: bytes,
    start: int,
    ram_ranges: tuple[tuple[int, int], ...] = DEFAULT_RAM_RANGES,
) -> MaskedFunc:
    """Compute a relocatable MIPS R5900 fingerprint for `code` loaded at `start`."""
    n = len(code) // 4
    end = start + n * 4
    raw = [struct.unpack_from("<I", code, 4 * i)[0] for i in range(n)]
    masks = [0xFFFFFFFF] * n
    opcodes = [_opcode_token(w) for w in raw]
    callees: list[tuple[int, int]] = []
    data_refs: list[tuple[int, str, int]] = []

    # Track `lui reg, hi16` candidates for RAM addresses: reg -> (lui_idx, hi16)
    pending_lui: dict[int, tuple[int, int]] = {}

    for i, w in enumerate(raw):
        pc = start + 4 * i
        op = (w >> 26) & 0x3F
        rs = (w >> 21) & 0x1F
        rt = (w >> 16) & 0x1F
        rd = (w >> 11) & 0x1F
        fn = w & 0x3F
        imm = w & 0xFFFF
        simm = _sx16(imm)

        # 1. Direct jumps: J (2) and JAL (3)
        if op in (2, 3):
            masks[i] = 0xFC000000
            target = ((pc + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
            if op == 3 or not (start <= target < end):
                callees.append((i, target))
            if op == 3:
                for r in _CALLER_SAVED_GPRS:
                    pending_lui.pop(r, None)
            continue

        # 2. $gp-relative memory/address ops (rs == 28)
        if rs == 28 and op in _SIGNED_OFFSET_OPS:
            masks[i] = 0xFFFF0000
            data_refs.append((i, "gp", simm))
            wr = _written_gpr(w)
            if wr is not None:
                pending_lui.pop(wr, None)
            continue

        # 3. LUI rt, hi16
        if op == 15 and rs == 0 and rt != 0:
            if _hi16_in_ram_ranges(imm, ram_ranges):
                pending_lui[rt] = (i, imm)
            else:
                pending_lui.pop(rt, None)
            continue

        # 4. Indexed global array propagation: addu/daddu rd, rs, rt where one operand is a pending LUI
        if op == 0 and fn in (32, 33, 44, 45) and rd != 0:
            src_lui = pending_lui.get(rs) or pending_lui.get(rt)
            if src_lui is not None:
                pending_lui[rd] = src_lui
                continue

        # 5. Consumers of a pending LUI (signed offset or ori)
        if rs in pending_lui:
            lui_idx, hi16 = pending_lui[rs]
            if op in _SIGNED_OFFSET_OPS:
                addr = ((hi16 << 16) + simm) & 0xFFFFFFFF
                if _in_ram_ranges(addr, ram_ranges):
                    masks[lui_idx] = 0xFFFF0000
                    masks[i] = 0xFFFF0000
                    data_refs.append((i, "abs", addr))
            elif op == 13:  # ori
                addr = ((hi16 << 16) | imm) & 0xFFFFFFFF
                if _in_ram_ranges(addr, ram_ranges):
                    masks[lui_idx] = 0xFFFF0000
                    masks[i] = 0xFFFF0000
                    data_refs.append((i, "abs", addr))

        # 6. Invalidate overwritten GPRs (and caller-saved on jalr)
        if op == 0 and fn == 9:  # jalr
            for r in _CALLER_SAVED_GPRS:
                pending_lui.pop(r, None)
        else:
            wr = _written_gpr(w)
            if wr is not None:
                pending_lui.pop(wr, None)

    masked_words = [raw[i] & masks[i] for i in range(n)]

    h_sig = hashlib.sha256()
    for w, m in zip(masked_words, masks):
        h_sig.update(struct.pack("<II", w, m))
    sig_hash = h_sig.hexdigest()[:16]

    h_op = hashlib.sha256()
    for tok in opcodes:
        h_op.update(struct.pack("<I", tok))
    opcode_hash = h_op.hexdigest()[:16]

    return MaskedFunc(
        start=start,
        size=n * 4,
        words=masked_words,
        masks=masks,
        opcodes=opcodes,
        sig_hash=sig_hash,
        opcode_hash=opcode_hash,
        callees=callees,
        data_refs=data_refs,
    )


def decode_db_words(words_hex: str, sparse_masks: list[list]) -> tuple[list[int], list[int]]:
    """Reconstruct (masked_words, masks) from compact DB representation."""
    n = len(words_hex) // 8
    words = [int(words_hex[8 * i: 8 * i + 8], 16) for i in range(n)]
    masks = [0xFFFFFFFF] * n
    for idx, mhex in sparse_masks:
        if 0 <= idx < n:
            masks[idx] = int(mhex, 16)
    return words, masks


# ---------------------------------------------------------------------------
# ELF loading & automatic function discovery (works with or without a CSV)
# ---------------------------------------------------------------------------

def load_elf_image(elf_path: str | Path) -> tuple[binary.Image, dict[int, str]]:
    """Load an ELF's PT_LOAD segments plus any .symtab function symbols."""
    elf_path = Path(elf_path)
    img = binary.Image(elf_path)
    syms: dict[int, str] = {}
    with elf_path.open("rb") as f:
        ef = ELFFile(f)
        for sec in ef.iter_sections():
            if sec.header.sh_type == "SHT_SYMTAB":
                for sym in sec.iter_symbols():
                    st_type = sym["st_info"]["type"]
                    val = sym["st_value"]
                    if st_type == "STT_FUNC" and val and sym.name:
                        syms[val] = sym.name
    return img, syms


def load_functions_csv(csv_path: str | Path) -> dict[int, binary.Func]:
    """Load function table from either Ghidra CSV (Name,Start,End,Size) or function_map.csv."""
    csv_path = Path(csv_path)
    res: dict[int, binary.Func] = {}
    with csv_path.open("r", encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        fields = set(reader.fieldnames or ())
        if "Start" in fields and "End" in fields:
            for r in reader:
                s, e = int(r["Start"], 16), int(r["End"], 16)
                name = (r.get("Name") or "").strip()
                if name.startswith(("entry_", "LAB_", "caseD_", "switchD_")) or name == "default":
                    continue
                if e > s:
                    res[s] = binary.Func(name or f"func_{s:08X}", s, e)
        elif "address" in fields and "size" in fields:
            for r in reader:
                if not r.get("address") or not r.get("size"):
                    continue
                s = int(r["address"], 16)
                sz = int(r["size"])
                if sz > 0:
                    name = (r.get("readable") or r.get("original") or f"func_{s:08X}").strip()
                    res[s] = binary.Func(name, s, s + sz)
        else:
            raise ValueError(f"Unrecognized CSV schema in {csv_path}: {sorted(fields)}")
    return res


def discover_functions_from_elf(
    img: binary.Image,
    symtab: dict[int, str] | None = None,
    code_end_hint: int | None = None,
) -> dict[int, binary.Func]:
    """Discover MIPS R5900 function boundaries directly from an ELF without Ghidra.

    Combines:
      1. ELF entry point + .symtab STT_FUNC symbols (if present),
      2. All valid `jal` targets inside executable/code segments,
      3. Stack-frame prologues (`addiu $sp, $sp, -N`) immediately following a
         `jr $ra` + delay slot or zero-padding.
    """
    symtab = symtab or {}
    # Pick the main code segment (segment containing entry, or largest non-empty PT_LOAD).
    non_empty = [(base, data) for base, data in img.segs if len(data) > 0]
    if not non_empty:
        return {}
    entry_segs = [(b, d) for b, d in non_empty if b <= img.entry < b + len(d)]
    code_base, code_data = entry_segs[0] if entry_segs else max(non_empty, key=lambda x: len(x[1]))
    code_len = len(code_data)
    if code_end_hint is not None and code_end_hint > code_base:
        code_len = min(code_len, code_end_hint - code_base)
    code_hi = code_base + (code_len & ~3)

    starts: set[int] = set()
    if code_base <= img.entry < code_hi and (img.entry & 3) == 0:
        starts.add(img.entry)
    for addr in symtab:
        if code_base <= addr < code_hi and (addr & 3) == 0:
            starts.add(addr)

    n_words = (code_hi - code_base) // 4
    words = [struct.unpack_from("<I", code_data, 4 * i)[0] for i in range(n_words)]

    # Scan for JAL targets (op == 3) and stack-frame prologues after jr $ra / nop padding.
    jal_targets: set[int] = set()
    for i, w in enumerate(words):
        if (w >> 26) == 3:  # jal
            pc = code_base + 4 * i
            tgt = ((pc + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
            if code_base <= tgt < code_hi and (tgt & 3) == 0:
                jal_targets.add(tgt)

    # Heuristic upper bound of .text: last JAL target + a generous margin if no hint given.
    if code_end_hint is None and jal_targets:
        last_code = max(jal_targets)
        # Advance to the next jr $ra + delay slot after last_code (up to +16KB)
        idx = (last_code - code_base) // 4
        limit = min(n_words, idx + 4096)
        end_idx = limit
        for j in range(idx, limit - 1):
            if words[j] == 0x03E00008:  # jr $ra
                end_idx = j + 2
                break
        code_hi = min(code_hi, code_base + end_idx * 4)
        n_words = (code_hi - code_base) // 4

    starts |= {t for t in jal_targets if code_base <= t < code_hi}

    # Find uncalled (e.g. vtable / function-pointer) functions via prologue after jr $ra + delay slot.
    for i in range(2, n_words):
        w = words[i]
        # addiu $sp, $sp, -imm  (op=9, rs=29, rt=29, imm<0)
        if (w >> 16) == 0x27BD and (w & 0x8000):
            prev1 = words[i - 1]
            prev2 = words[i - 2]
            prev3 = words[i - 3] if i >= 3 else 0
            # Preceded by (jr $ra; delay_slot) or nop padding after (jr $ra; delay_slot)
            if prev2 == 0x03E00008 or (prev1 == 0 and (prev3 == 0x03E00008 or prev2 == 0)):
                starts.add(code_base + 4 * i)

    sorted_starts = sorted(starts)
    funcs: dict[int, binary.Func] = {}
    for k, s in enumerate(sorted_starts):
        nxt = sorted_starts[k + 1] if k + 1 < len(sorted_starts) else code_hi
        # Trim trailing zero-padding (0x00000000) after the last jr $ra + delay slot.
        e = nxt
        s_idx = (s - code_base) // 4
        e_idx = (e - code_base) // 4
        while e_idx - s_idx > 2 and words[e_idx - 1] == 0:
            # Don't strip a nop that IS the delay slot of a branch/jump!
            prev_op = (words[e_idx - 2] >> 26) & 0x3F
            prev_fn = words[e_idx - 2] & 0x3F
            is_ctrl = (
                prev_op in (1, 2, 3, 4, 5, 6, 7, 20, 21, 22, 23)
                or (prev_op == 0 and prev_fn in (8, 9))
                or (prev_op in (17, 18) and ((words[e_idx - 2] >> 21) & 31) == 8)
            )
            if is_ctrl:
                break
            e_idx -= 1
        e = code_base + e_idx * 4
        if e > s:
            name = symtab.get(s, f"func_{s:08X}")
            funcs[s] = binary.Func(name, s, e)
    return funcs


# ---------------------------------------------------------------------------
# Signature Database builder & loader
# ---------------------------------------------------------------------------

def _sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def build_signature_db(
    elf_path: str | Path | None = None,
    function_map_path: str | Path | None = None,
    data_map_path: str | Path | None = None,
    gp_value: int | None = None,
) -> dict:
    """Build a portable JSON-serializable signature database from a reference ELF + maps."""
    cfg = load_config()
    elf_p = Path(elf_path) if elf_path else Path(cfg["inputs"]["elf"])
    fmap_p = Path(function_map_path) if function_map_path else names.FUNCTION_MAP
    dmap_p = Path(data_map_path) if data_map_path else names.DATA_MAP

    if gp_value is None:
        gp_str = cfg.get("pcsx2", {}).get("gp")
        gp_value = int(gp_str, 16) if gp_str else None

    img, _ = load_elf_image(elf_p)
    fmap_rows = names.read_rows(fmap_p)
    dmap_rows = names.read_rows(dmap_p) if dmap_p.exists() else []

    # Map source addresses -> readable name (for callee graph & data_map porting)
    addr_to_name: dict[int, str] = {}
    for r in fmap_rows:
        addr = int(r["address"], 16)
        addr_to_name[addr] = (r.get("readable") or r["original"]).strip()

    data_by_addr: dict[int, dict] = {}
    data_by_gpoff: dict[int, dict] = {}
    for r in dmap_rows:
        orig = r["original"].strip()
        rd = (r.get("readable") or orig).strip()
        addr = int(r["address"], 16)
        entry = {
            "original": orig,
            "address": f"0x{addr:08X}",
            "readable": rd,
            "confidence": r.get("confidence", ""),
            "module": r.get("module", ""),
            "notes": r.get("notes", ""),
        }
        # D_FFFFxxxx are signed 16-bit $gp offsets
        if addr >= 0xFFFF0000:
            gpoff = _sx16(addr & 0xFFFF)
            data_by_gpoff[gpoff] = entry
            if gp_value is not None:
                data_by_addr.setdefault((gp_value + gpoff) & 0xFFFFFFFF, entry)
        else:
            data_by_addr[addr] = entry
            if gp_value is not None:
                diff = addr - gp_value
                if -0x8000 <= diff <= 0x7FFF:
                    data_by_gpoff.setdefault(diff, entry)

    sig_counts: Counter[str] = Counter()
    entries: list[dict] = []

    for r in fmap_rows:
        addr = int(r["address"], 16)
        size = int(r["size"]) if r.get("size") else 0
        if size <= 0:
            continue
        try:
            code = img.read(addr, size)
        except ValueError:
            continue
        mf = mask_function(code, addr)
        sig_counts[mf.sig_hash] += 1

        # Resolve direct callees to readable names (or original func_XXXXXXXX)
        callees_out = []
        for idx, tgt in mf.callees:
            callees_out.append([idx, addr_to_name.get(tgt, f"func_{tgt:08X}")])

        # Record references to known data_map globals
        named_data_refs = []
        for idx, kind, val in mf.data_refs:
            dentry = None
            if kind == "gp":
                dentry = data_by_gpoff.get(val)
                if dentry is None and gp_value is not None:
                    dentry = data_by_addr.get((gp_value + val) & 0xFFFFFFFF)
            else:
                dentry = data_by_addr.get(val)
            if dentry is not None:
                named_data_refs.append([idx, kind, dentry["readable"]])

        entries.append({
            "original": r["original"].strip(),
            "address": f"0x{addr:08X}",
            "size": mf.size,
            "insn_count": mf.insn_count,
            "readable": (r.get("readable") or "").strip(),
            "ghidra_name": (r.get("ghidra_name") or "").strip(),
            "confidence": (r.get("confidence") or "").strip(),
            "status": (r.get("status") or "").strip(),
            "module": (r.get("module") or "").strip(),
            "path": (r.get("path") or "").strip(),
            "notes": (r.get("notes") or "").strip(),
            "sig_hash": mf.sig_hash,
            "opcode_hash": mf.opcode_hash,
            "words": mf.words_hex(),
            "masks": mf.sparse_masks(),
            "callees": callees_out,
            "data_refs": named_data_refs,
        })

    for e in entries:
        e["unique_in_source"] = sig_counts[e["sig_hash"]] == 1

    unique_count = sum(1 for e in entries if e["unique_in_source"])
    colliding_groups = sum(1 for c in sig_counts.values() if c > 1)

    db = {
        "schema_version": SCHEMA_VERSION,
        "source": {
            "elf_name": elf_p.name,
            "elf_sha256": _sha256_file(elf_p),
            "gp": f"0x{gp_value:08X}" if gp_value is not None else "",
            "function_count": len(entries),
            "unique_sig_count": unique_count,
            "colliding_sig_groups": colliding_groups,
            "data_symbol_count": len(dmap_rows),
        },
        "data_symbols": [
            {
                "original": r["original"].strip(),
                "address": r["address"].strip(),
                "readable": (r.get("readable") or "").strip(),
                "confidence": (r.get("confidence") or "").strip(),
                "module": (r.get("module") or "").strip(),
                "notes": (r.get("notes") or "").strip(),
            }
            for r in dmap_rows
        ],
        "functions": entries,
    }
    return db


def save_signature_db(db: dict, path: str | Path) -> None:
    p = Path(path)
    p.parent.mkdir(parents=True, exist_ok=True)
    tmp = p.with_suffix(".tmp")
    tmp.write_text(json.dumps(db, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    tmp.replace(p)


def load_signature_db(path: str | Path) -> dict:
    return json.loads(Path(path).read_text(encoding="utf-8"))


# ---------------------------------------------------------------------------
# Multi-stage Matcher
# ---------------------------------------------------------------------------

@dataclass
class FunctionMatch:
    src_name: str           # readable name from DB (or original)
    src_original: str       # func_XXXXXXXX in source binary
    src_address: str
    dst_address: int        # matched address in target binary
    dst_size: int
    tier: str               # exact_unique | exact_callgraph | callgraph_fuzzy | fuzzy_opcode | fuzzy_masked
    score: float            # 0.0 .. 1.0
    module: str = ""
    confidence: str = ""
    ghidra_name: str = ""
    path: str = ""
    notes: str = ""

    def to_dict(self) -> dict:
        return {
            "readable": self.src_name,
            "src_original": self.src_original,
            "src_address": self.src_address,
            "dst_address": f"0x{self.dst_address:08X}",
            "dst_original": f"func_{self.dst_address:08X}",
            "dst_size": self.dst_size,
            "tier": self.tier,
            "score": round(self.score, 4),
            "module": self.module,
            "confidence": self.confidence,
            "ghidra_name": self.ghidra_name,
            "path": self.path,
            "notes": self.notes,
        }


@dataclass
class DataMatch:
    readable: str
    dst_address: int | None
    dst_gp_offset: int | None
    votes: int
    total_votes: int
    module: str = ""
    confidence: str = ""
    notes: str = ""


@dataclass
class MatchResult:
    matches: list[FunctionMatch]
    data_matches: list[DataMatch]
    unmatched_src: list[str]
    unmatched_dst: list[int]
    stats: dict = field(default_factory=dict)


def _masked_similarity(
    words_a: list[int],
    masks_a: list[int],
    words_b: list[int],
    masks_b: list[int],
) -> float:
    """Similarity in [0, 1] between two masked instruction streams."""
    if not words_a or not words_b:
        return 0.0
    if len(words_a) == len(words_b):
        exact = 0
        for wa, ma, wb, mb in zip(words_a, masks_a, words_b, masks_b):
            m = ma & mb
            if (wa & m) == (wb & m):
                exact += 1
        return exact / len(words_a)
    # Sequence alignment on masked words (fast enough for same-length-window candidates)
    return SequenceMatcher(None, words_a, words_b, autojunk=False).ratio()


def _opcode_similarity(ops_a: list[int], ops_b: list[int]) -> float:
    if not ops_a or not ops_b:
        return 0.0
    if ops_a == ops_b:
        return 1.0
    return SequenceMatcher(None, ops_a, ops_b, autojunk=False).ratio()


def _entry_key(e: dict) -> str:
    return e["readable"] or e["original"]


def _is_sdk_entry(e: dict) -> bool:
    if e.get("confidence") == "sdk":
        return True
    p = (e.get("path") or "").replace("\\", "/")
    return p.startswith("src/sdk/")


def match_database_to_elf(
    db: dict,
    target_elf: str | Path,
    target_functions_csv: str | Path | None = None,
    *,
    sdk_only: bool = False,
    min_fuzzy: float = 0.85,
    enable_fuzzy: bool = True,
    target_gp: int | None = None,
) -> MatchResult:
    """Match functions in `db` against `target_elf` (with optional `target_functions_csv`)."""
    img, symtab = load_elf_image(target_elf)
    if target_functions_csv:
        dst_funcs = load_functions_csv(target_functions_csv)
    else:
        dst_funcs = discover_functions_from_elf(img, symtab)

    # 1. Fingerprint every target function
    dst_mf: dict[int, MaskedFunc] = {}
    dst_by_sig: dict[str, list[int]] = defaultdict(list)
    dst_by_op: dict[str, list[int]] = defaultdict(list)
    dst_callers: dict[int, list[tuple[int, int]]] = defaultdict(list)  # callee_addr -> [(caller_addr, call_order)]

    for addr, fn in dst_funcs.items():
        try:
            code = img.read(fn.start, fn.size)
        except ValueError:
            continue
        mf = mask_function(code, fn.start)
        dst_mf[addr] = mf
        dst_by_sig[mf.sig_hash].append(addr)
        dst_by_op[mf.opcode_hash].append(addr)
        for order, (_, tgt) in enumerate(mf.callees):
            if tgt in dst_funcs:
                dst_callers[tgt].append((addr, order))

    # 2. Index source DB entries
    src_entries = [e for e in db["functions"] if (not sdk_only or _is_sdk_entry(e))]
    src_by_name: dict[str, dict] = {}
    src_by_sig: dict[str, list[dict]] = defaultdict(list)
    src_by_op: dict[str, list[dict]] = defaultdict(list)
    src_callers: dict[str, list[tuple[str, int]]] = defaultdict(list)  # callee_name -> [(caller_name, call_order)]

    for e in src_entries:
        k = _entry_key(e)
        src_by_name[k] = e
        src_by_sig[e["sig_hash"]].append(e)
        src_by_op[e["opcode_hash"]].append(e)

    for e in src_entries:
        k = _entry_key(e)
        for order, (_, callee_name) in enumerate(e.get("callees", [])):
            if callee_name in src_by_name:
                src_callers[callee_name].append((k, order))

    # Matching state: src_name -> FunctionMatch, dst_addr -> src_name
    matched_src: dict[str, FunctionMatch] = {}
    matched_dst: dict[int, str] = {}

    def record(e: dict, dst_addr: int, tier: str, score: float) -> None:
        k = _entry_key(e)
        if k in matched_src or dst_addr in matched_dst:
            return
        matched_src[k] = FunctionMatch(
            src_name=k,
            src_original=e["original"],
            src_address=e["address"],
            dst_address=dst_addr,
            dst_size=dst_mf[dst_addr].size,
            tier=tier,
            score=score,
            module=e.get("module", ""),
            confidence=e.get("confidence", ""),
            ghidra_name=e.get("ghidra_name", ""),
            path=e.get("path", ""),
            notes=e.get("notes", ""),
        )
        matched_dst[dst_addr] = k

    # -----------------------------------------------------------------------
    # Stage 1: Exact unique relocatable signature match
    # -----------------------------------------------------------------------
    for sig_hash, s_list in src_by_sig.items():
        if len(s_list) == 1:
            d_list = dst_by_sig.get(sig_hash, [])
            if len(d_list) == 1:
                record(s_list[0], d_list[0], "exact_unique", 1.0)

    # -----------------------------------------------------------------------
    # Stage 2: Iterative call-graph propagation & collision disambiguation
    # -----------------------------------------------------------------------
    # Cache decoded source words/masks lazily for similarity checks
    _src_decoded: dict[str, tuple[list[int], list[int], list[int]]] = {}

    def get_src_decoded(k: str) -> tuple[list[int], list[int], list[int]]:
        if k not in _src_decoded:
            e = src_by_name[k]
            w, m = decode_db_words(e["words"], e["masks"])
            ops = [_opcode_token(x) for x in w]
            _src_decoded[k] = (w, m, ops)
        return _src_decoded[k]

    for _round in range(12):
        added = 0

        # 2a. Caller -> Callee propagation: if caller A is matched to A', align their callees!
        votes_exact: dict[tuple[str, int], int] = Counter()
        votes_fuzzy: dict[tuple[str, int], list[float]] = defaultdict(list)

        for src_caller, m_caller in list(matched_src.items()):
            s_entry = src_by_name[src_caller]
            s_callees = s_entry.get("callees", [])
            d_mf = dst_mf[m_caller.dst_address]
            d_callees = d_mf.callees
            if not s_callees or not d_callees:
                continue

            # Align callees by exact call-order if counts match, or by insn_idx if sizes match
            pairs: list[tuple[str, int]] = []
            if len(s_callees) == len(d_callees):
                for (_, sc_name), (_, dc_addr) in zip(s_callees, d_callees):
                    pairs.append((sc_name, dc_addr))
            elif s_entry["insn_count"] == d_mf.insn_count:
                d_by_idx = {idx: tgt for idx, tgt in d_callees}
                for idx, sc_name in s_callees:
                    if idx in d_by_idx:
                        pairs.append((sc_name, d_by_idx[idx]))

            for sc_name, dc_addr in pairs:
                if sc_name not in src_by_name or dc_addr not in dst_mf:
                    continue
                if sc_name in matched_src or dc_addr in matched_dst:
                    continue
                se = src_by_name[sc_name]
                dm = dst_mf[dc_addr]
                if se["sig_hash"] == dm.sig_hash:
                    votes_exact[(sc_name, dc_addr)] += 1
                elif enable_fuzzy:
                    sw, sm, sops = get_src_decoded(sc_name)
                    sim = max(
                        _masked_similarity(sw, sm, dm.words, dm.masks),
                        0.95 * _opcode_similarity(sops, dm.opcodes),
                    )
                    if sim >= min_fuzzy:
                        votes_fuzzy[(sc_name, dc_addr)].append(sim)

        # 2b. Callee -> Caller propagation for colliding exact signatures
        for sig_hash, s_list in src_by_sig.items():
            rem_s = [e for e in s_list if _entry_key(e) not in matched_src]
            rem_d = [a for a in dst_by_sig.get(sig_hash, []) if a not in matched_dst]
            if not rem_s or not rem_d:
                continue
            if len(rem_s) == 1 and len(rem_d) == 1:
                record(rem_s[0], rem_d[0], "exact_callgraph", 0.99)
                added += 1
                continue
            # Match by already-matched callees
            for e in rem_s:
                k = _entry_key(e)
                s_known = {
                    (order, matched_src[cn].dst_address)
                    for order, (_, cn) in enumerate(e.get("callees", []))
                    if cn in matched_src
                }
                if not s_known:
                    continue
                for da in rem_d:
                    d_known = {(order, tgt) for order, (_, tgt) in enumerate(dst_mf[da].callees)}
                    overlap = len(s_known & d_known)
                    if overlap:
                        votes_exact[(k, da)] += overlap

        # Commit unambiguous exact call-graph votes (highest votes first)
        for (sc_name, dc_addr), _v in sorted(votes_exact.items(), key=lambda kv: -kv[1]):
            if sc_name not in matched_src and dc_addr not in matched_dst:
                record(src_by_name[sc_name], dc_addr, "exact_callgraph", 0.99)
                added += 1

        # Commit fuzzy call-graph matches (caller already matched, callee slightly modified)
        for (sc_name, dc_addr), sims in sorted(
            votes_fuzzy.items(), key=lambda kv: (-len(kv[1]), -max(kv[1]))
        ):
            if sc_name not in matched_src and dc_addr not in matched_dst:
                record(src_by_name[sc_name], dc_addr, "callgraph_fuzzy", max(sims))
                added += 1

        if added == 0:
            break

    # -----------------------------------------------------------------------
    # Stage 3: Structural / fuzzy fallback for remaining unmatched functions
    # -----------------------------------------------------------------------
    if enable_fuzzy:
        # 3a. Unique exact opcode_hash match (register- & immediate-agnostic)
        for op_hash, s_list in src_by_op.items():
            rem_s = [e for e in s_list if _entry_key(e) not in matched_src and e["insn_count"] >= 6]
            rem_d = [a for a in dst_by_op.get(op_hash, []) if a not in matched_dst]
            if len(rem_s) == 1 and len(rem_d) == 1:
                se = rem_s[0]
                da = rem_d[0]
                sw, sm, _ = get_src_decoded(_entry_key(se))
                sim = _masked_similarity(sw, sm, dst_mf[da].words, dst_mf[da].masks)
                if sim >= min_fuzzy * 0.85:
                    record(se, da, "fuzzy_opcode", max(sim, 0.90))

        # 3b. Windowed masked-instruction similarity for non-trivial functions (>= 12 insns)
        rem_src_list = [e for e in src_entries if _entry_key(e) not in matched_src and e["insn_count"] >= 12]
        rem_dst_by_len: dict[int, list[int]] = defaultdict(list)
        for a, dm in dst_mf.items():
            if a not in matched_dst and dm.insn_count >= 12:
                rem_dst_by_len[dm.insn_count].append(a)

        fuzzy_proposals: list[tuple[float, str, int]] = []
        for e in rem_src_list:
            k = _entry_key(e)
            n_s = e["insn_count"]
            sw, sm, sops = get_src_decoded(k)
            tol = max(2, int(n_s * 0.15))
            cands: list[int] = []
            for ln in range(max(12, n_s - tol), n_s + tol + 1):
                cands.extend(rem_dst_by_len.get(ln, ()))
            if not cands:
                continue

            best_score = 0.0
            second_score = 0.0
            best_addr = -1
            # Precompute known matched callees of source function for neighbor bonus
            s_callee_dsts = {
                matched_src[cn].dst_address
                for _, cn in e.get("callees", [])
                if cn in matched_src
            }
            for da in cands:
                dm = dst_mf[da]
                # Fast length-ratio upper bound check
                sim_m = _masked_similarity(sw, sm, dm.words, dm.masks)
                sim = sim_m
                if sim_m < min_fuzzy and sim_m >= min_fuzzy - 0.15:
                    sim_op = _opcode_similarity(sops, dm.opcodes)
                    sim = 0.6 * sim_m + 0.4 * sim_op
                if s_callee_dsts and dm.callees:
                    d_targets = {tgt for _, tgt in dm.callees}
                    if s_callee_dsts & d_targets:
                        sim = min(0.99, sim + 0.03)
                if sim > best_score:
                    second_score = best_score
                    best_score = sim
                    best_addr = da
                elif sim > second_score:
                    second_score = sim

            if best_addr != -1 and best_score >= min_fuzzy and (best_score - second_score) >= 0.02:
                fuzzy_proposals.append((best_score, k, best_addr))

        for score, k, da in sorted(fuzzy_proposals, key=lambda x: -x[0]):
            if k not in matched_src and da not in matched_dst:
                record(src_by_name[k], da, "fuzzy_masked", score)

    # -----------------------------------------------------------------------
    # Stage 4: Global data symbol porting (data_map.csv)
    # -----------------------------------------------------------------------
    data_votes_abs: dict[str, Counter[int]] = defaultdict(Counter)
    data_votes_gp: dict[str, Counter[int]] = defaultdict(Counter)
    data_meta = {d["readable"]: d for d in db.get("data_symbols", []) if d.get("readable")}

    for src_name, fm in matched_src.items():
        se = src_by_name[src_name]
        s_refs = se.get("data_refs", [])
        if not s_refs:
            continue
        dm = dst_mf[fm.dst_address]
        if se["insn_count"] != dm.insn_count:
            continue
        d_refs_by_idx = {(idx, kind): val for idx, kind, val in dm.data_refs}
        for idx, kind, dname in s_refs:
            val = d_refs_by_idx.get((idx, kind))
            if val is None:
                continue
            if kind == "gp":
                data_votes_gp[dname][val] += 1
                if target_gp is not None:
                    data_votes_abs[dname][(target_gp + val) & 0xFFFFFFFF] += 1
            else:
                data_votes_abs[dname][val] += 1

    data_matches: list[DataMatch] = []
    all_dnames = sorted(set(data_votes_abs) | set(data_votes_gp))
    for dname in all_dnames:
        meta = data_meta.get(dname, {})
        abs_c = data_votes_abs.get(dname)
        gp_c = data_votes_gp.get(dname)
        dst_addr, votes_a, tot_a = (None, 0, 0)
        dst_gpoff, votes_g, tot_g = (None, 0, 0)
        if abs_c:
            dst_addr, votes_a = abs_c.most_common(1)[0]
            tot_a = sum(abs_c.values())
        if gp_c:
            dst_gpoff, votes_g = gp_c.most_common(1)[0]
            tot_g = sum(gp_c.values())
        data_matches.append(DataMatch(
            readable=dname,
            dst_address=dst_addr,
            dst_gp_offset=dst_gpoff,
            votes=max(votes_a, votes_g),
            total_votes=max(tot_a, tot_g),
            module=meta.get("module", ""),
            confidence=meta.get("confidence", ""),
            notes=meta.get("notes", ""),
        ))

    # Build final summary
    matches = sorted(matched_src.values(), key=lambda m: m.dst_address)
    unmatched_src = sorted(_entry_key(e) for e in src_entries if _entry_key(e) not in matched_src)
    unmatched_dst = sorted(a for a in dst_mf if a not in matched_dst)
    tier_counts = Counter(m.tier for m in matches)

    stats = {
        "source_functions": len(src_entries),
        "target_functions": len(dst_mf),
        "matched": len(matches),
        "unmatched_source": len(unmatched_src),
        "unmatched_target": len(unmatched_dst),
        "match_rate_source": round(len(matches) / len(src_entries), 4) if src_entries else 0.0,
        "by_tier": dict(tier_counts),
        "data_symbols_matched": len(data_matches),
    }

    return MatchResult(
        matches=matches,
        data_matches=data_matches,
        unmatched_src=unmatched_src,
        unmatched_dst=unmatched_dst,
        stats=stats,
    )


# ---------------------------------------------------------------------------
# Exporters for downstream porting ecosystems
# ---------------------------------------------------------------------------

def export_function_map_csv(result: MatchResult, out_path: str | Path) -> None:
    """Export matched functions in `symbols/function_map.csv` schema."""
    rows = []
    for m in result.matches:
        rows.append({
            "original": f"func_{m.dst_address:08X}",
            "address": f"0x{m.dst_address:08X}",
            "size": str(m.dst_size),
            "ghidra_name": m.ghidra_name,
            "readable": m.src_name,
            "confidence": m.confidence or ("certain" if m.score >= 0.99 else "likely"),
            "status": "named",
            "module": m.module,
            "path": m.path,
            "notes": f"matched:{m.tier}({m.score:.2f}) from {m.src_original}" + (f" | {m.notes}" if m.notes else ""),
        })
    names.write_rows(Path(out_path), rows)


def export_data_map_csv(result: MatchResult, out_path: str | Path) -> None:
    """Export ported global data symbols in `symbols/data_map.csv` schema."""
    rows = []
    for d in result.data_matches:
        if d.dst_address is not None:
            addr = d.dst_address
        elif d.dst_gp_offset is not None:
            addr = (0xFFFF0000 | (d.dst_gp_offset & 0xFFFF)) if d.dst_gp_offset < 0 else (d.dst_gp_offset & 0xFFFF)
        else:
            continue
        gp_note = ""
        if d.dst_gp_offset is not None:
            sign = "-" if d.dst_gp_offset < 0 else "+"
            gp_note = f", gp{sign}0x{abs(d.dst_gp_offset):X}"
        rows.append({
            "original": f"D_{addr:08X}",
            "address": f"0x{addr:08X}",
            "size": "",
            "ghidra_name": "",
            "readable": d.readable,
            "confidence": d.confidence or "likely",
            "status": "named",
            "module": d.module,
            "path": "",
            "notes": f"ported_data({d.votes}/{d.total_votes} votes{gp_note})" + (f" | {d.notes}" if d.notes else ""),
        })
    names.write_rows(Path(out_path), rows)


def export_ps2recomp_toml(result: MatchResult, out_path: str | Path) -> None:
    """Export PS2Recomp-compatible TOML snippet (`stubs` for SDK + `symbols` map)."""
    sdk_stubs = [
        m for m in result.matches
        if m.confidence == "sdk" or (m.path or "").replace("\\", "/").startswith("src/sdk/")
    ]
    lines = [
        "# Auto-generated by ps2tr.signatures (sigmatch.py)",
        f"# Matched {len(result.matches)} functions ({len(sdk_stubs)} SDK/runtime).",
        "",
        "[general]",
        "stubs = [",
    ]
    for m in sdk_stubs:
        lines.append(f'  "{m.src_name}@0x{m.dst_address:08X}",')
    lines.append("]")
    lines.append("")
    lines.append("[symbols]")
    lines.append("# All matched functions (address -> readable name)")
    for m in result.matches:
        lines.append(f'"0x{m.dst_address:08X}" = "{m.src_name}"  # {m.tier} ({m.score:.2f})')
    p = Path(out_path)
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text("\n".join(lines) + "\n", encoding="utf-8")


def export_ghidra_csv(result: MatchResult, out_path: str | Path) -> None:
    """Export Ghidra-friendly symbol CSV (`Name,Start,End,Size,Tier,Score,Module`)."""
    p = Path(out_path)
    p.parent.mkdir(parents=True, exist_ok=True)
    with p.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "Start", "End", "Size", "Tier", "Score", "Module"])
        for m in result.matches:
            w.writerow([
                m.src_name,
                f"0x{m.dst_address:08X}",
                f"0x{m.dst_address + m.dst_size:08X}",
                m.dst_size,
                m.tier,
                f"{m.score:.4f}",
                m.module,
            ])


def export_match_report(result: MatchResult, out_path: str | Path) -> None:
    p = Path(out_path)
    p.parent.mkdir(parents=True, exist_ok=True)
    payload = {
        "stats": result.stats,
        "matches": [m.to_dict() for m in result.matches],
        "data_matches": [
            {
                "readable": d.readable,
                "dst_address": f"0x{d.dst_address:08X}" if d.dst_address is not None else None,
                "dst_gp_offset": d.dst_gp_offset,
                "votes": d.votes,
                "total_votes": d.total_votes,
            }
            for d in result.data_matches
        ],
        "unmatched_source": result.unmatched_src,
        "unmatched_target": [f"0x{a:08X}" for a in result.unmatched_dst],
    }
    p.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
