#!/usr/bin/env python
"""Readability workflow for the translated C: function map, binary-neutral renames, verification gate, progress.

The translated code (work/<ADDR>/candidate.c) is behaviour-proven against the original game. This tool makes it
readable WITHOUT changing the compiled result:

  * symbols/function_map.csv maps every ps2recomp-style name (func_XXXXXXXX) to a readable name (see ps2tr/names.py:
    readable identifiers are mapped back to address names right before GCC, so symbols never change);
  * `baseline` records, per function, a name-insensitive hash of the compiled object (sections, relocations, global
    symbols) plus the sha256 of the full ELF; `verify` recompiles and compares. Any edit that changes machine code,
    data layout or the link FAILS the gate.

Run with the project's venv:  .venv/Scripts/python readable.py <command>

  init                         create/refresh symbols/function_map.csv (never overwrites readable/status/notes)
  status [--write]             progress numbers (--write refreshes the block in memory/READABILITY.md)
  next [N] [--kind c|asm|any] [--status todo|named|cleaned] [--module M] [--order ready|fanin|small|smell]
  show ADDR                    map row, callers/callees (with readable names), doc comment, hints
  brief ADDR [ADDR ...] [--lines N]   several functions from ONE scan: header line + source (use this, not shell loops over show/callers)
  callers ADDR | callees ADDR
  rename TARGET NAME [--confidence C] [--module M] [--note T]   TARGET = ADDR | func_X | D_XXXXXXXX (global data);
                               NAME '-' reverts to the address name
  rename-batch FILE            lines: TARGET,NAME[,confidence[,module[,note]]]   (one gate run for the whole batch)
  globals [N]                  the N most-referenced global data symbols still named D_XXXXXXXX
  set ADDR [--status S] [--module M] [--confidence C] [--note T]   metadata; promoting to cleaned/done runs verify
  baseline [--force] [--no-full]   record object hashes + full ELF hash of the CURRENT sources (do this once)
  verify [ADDR ...] [--changed] [--all] [--full] [--accept]
  check                        map/source consistency (duplicates, collisions, stale address names)
  sdk-names [--apply N]        list / apply Ghidra-recognised SDK names as readable names
  foreign [ADDR ...]           files whose code differs from git HEAD beyond renames/comments (git status cannot tell)
  clusters [N] [--window HEX] [--min-todo K]   address windows ranked as work units
  guard begin|end|status|reset [--full]        safety rails for the unattended loop (see the skill, autonomous mode)
"""
import argparse
import csv
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from datetime import datetime, timezone
from pathlib import Path

from elftools.elf.elffile import ELFFile

_REPO_ROOT = Path(__file__).resolve().parent.parent
if str(_REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT))

from ps2tr import ROOT, binary, compiler, load_opt_levels, names

WORK = ROOT / "work"
MEM = ROOT / "memory"
MANIFEST = ROOT / "symbols" / "readability_baseline.json"
PROGRESS_MD = MEM / "READABILITY.md"
SCRATCH = WORK / "_readable"
FMAP = names.FUNCTION_MAP
STATUSES = ("todo", "named", "cleaned", "done")
CONFIDENCES = ("", "sdk", "certain", "likely", "guess")
MARK_BEGIN, MARK_END = "<!-- progress:start -->", "<!-- progress:end -->"

# Things that make decompiled-style code hard to read; `smell` counts them (lower = more readable).
SMELL_RE = re.compile(
    r"\b(?:[a-z]{0,3}[A-Za-z]Var\d+|param_\d+|local_[0-9a-fA-F]+|auStack_?\w*|uStack_?\w*|unaff_\w+|"
    r"in_(?:[astvk]\d{1,2}|f\d{1,2}|ra|sp|gp|fp|hi|lo|zero)|DAT_\w+|"
    r"FUN_\w+|PTR_\w+|LAB_\w+|func_[0-9A-Fa-f]{8}|D_[0-9A-Fa-f]{8}|goto)\b|\bGP(?:8|16|32|F32)\(\s*0x|"
    r"\(\s*(?:u8|s8|u16|s16|u32|s32|f32|void)\s*\*\s*\)\s*\([^()]*\+\s*0x[0-9A-Fa-f]+\s*\)")
CALLEE_RE = re.compile(r"\bfunc_([0-9A-Fa-f]{8})\b")


# ----------------------------------------------------------------------------------------------- utilities
def die(msg: str, code: int = 2) -> "None":
    print(msg, file=sys.stderr)
    sys.exit(code)


@contextmanager
def locked(path: Path, timeout: float = 300.0):
    lock = str(path) + ".lock"
    path.parent.mkdir(parents=True, exist_ok=True)
    t0 = time.time()
    while True:
        try:
            os.close(os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY))
            break
        except FileExistsError:
            if time.time() - t0 > timeout:  # stale lock from a killed process
                try:
                    os.remove(lock)
                except OSError:
                    pass
                t0 = time.time()
            time.sleep(0.05)
    try:
        yield
    finally:
        try:
            os.remove(lock)
        except OSError:
            pass


def parse_addr(s: str) -> int:
    s = s.strip()
    s = re.sub(r"^(?:func_|0x)", "", s, flags=re.I)
    try:
        return int(s, 16)
    except ValueError:
        for r in names.read_rows(FMAP):          # a readable function name works wherever an address does
            if r["readable"] == s:
                return int(r["address"], 16)
        die(f"bad address or unknown function name: {s!r}")


def A(addr: int) -> str:
    return f"{addr:08X}"


def cand(addr: int) -> Path:
    return names.source_path(addr)


def all_addrs() -> list[int]:
    return names.all_source_addrs()


def read_text(path: Path) -> str:
    return path.read_bytes().decode("utf-8", errors="surrogateescape")


def write_text(path: Path, text: str) -> None:
    path.write_bytes(text.encode("utf-8", errors="surrogateescape"))


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def src_sha(addr: int) -> str:
    return sha(cand(addr).read_bytes())


def load_rows() -> dict[str, dict]:
    rows = names.read_rows(FMAP)
    if not rows:
        die("symbols/function_map.csv is missing or empty: run `readable.py init`")
    return {r["original"]: r for r in rows}


def row_of(rows: dict, addr: int) -> dict:
    r = rows.get(f"func_{A(addr)}")
    if r is None:
        die(f"no row for func_{A(addr)} in the function map")
    return r


def label(r: dict) -> str:
    return r["readable"] or r["original"]


# ----------------------------------------------------------------------------------------------- object identity
SHF_ALLOC = 0x2


def obj_identity(path: Path) -> str:
    """Name-insensitive hash of what the link consumes from one object: allocatable sections in order (kind, flags,
    alignment, size, bytes), their relocations (targets by name for global symbols, by section/offset for locals) and
    the defined global symbols. Renaming locals/statics/comments cannot change it; changing code or data does."""
    h = hashlib.sha256()
    with open(path, "rb") as f:
        elf = ELFFile(f)
        secs = list(elf.iter_sections())
        alloc = [i for i, s in enumerate(secs) if s["sh_flags"] & SHF_ALLOC and s["sh_type"] in ("SHT_PROGBITS", "SHT_NOBITS")]
        ordn = {i: k for k, i in enumerate(alloc)}
        symtab = elf.get_section_by_name(".symtab")
        syms = list(symtab.iter_symbols())

        def symkey(sym) -> tuple:
            shndx, bind = sym["st_shndx"], sym["st_info"]["bind"]
            if shndx == "SHN_UNDEF" or bind != "STB_LOCAL":
                return ("G", sym.name)
            if sym["st_info"]["type"] == "STT_SECTION":
                return ("S", ordn.get(shndx, -1))
            return ("L", ordn.get(shndx, -1), sym["st_value"])

        for i in alloc:
            s = secs[i]
            parts = s.name.split(".")
            kind = "." + parts[1] if len(parts) > 1 else s.name  # .text.func_X -> .text (the link script matches on it)
            h.update(repr((kind, s["sh_type"], s["sh_flags"], s["sh_addralign"], s["sh_size"], s["sh_entsize"])).encode())
            if s["sh_type"] != "SHT_NOBITS":
                h.update(s.data())
        for s in secs:
            if s["sh_type"] in ("SHT_REL", "SHT_RELA") and s["sh_info"] in ordn:
                for r in s.iter_relocations():
                    h.update(repr((ordn[s["sh_info"]], r["r_offset"], r["r_info_type"], symkey(syms[r["r_info_sym"]]),
                                   getattr(r.entry, "r_addend", 0))).encode())
        defined = sorted((sym.name, ordn.get(sym["st_shndx"], -1) if isinstance(sym["st_shndx"], int) else sym["st_shndx"],
                          sym["st_value"], sym["st_size"], sym["st_info"]["type"])
                         for sym in syms if sym.name and sym["st_info"]["bind"] != "STB_LOCAL" and sym["st_shndx"] != "SHN_UNDEF")
        h.update(repr(defined).encode())
    return h.hexdigest()


def opt_map() -> dict[int, str]:
    """Per-function opt level exactly as build_full_elf.py derives it (from symbols/opt_levels.json)."""
    return {int(a, 16): opt for a, opt in load_opt_levels().items()}


def compile_many(addrs: list[int], outdir: Path, jobs: int | None = None) -> dict[int, tuple[Path | None, str]]:
    om = opt_map()
    outdir.mkdir(parents=True, exist_ok=True)

    def one(a: int):
        obj = outdir / f"{A(a)}.o"
        ok, log = compiler.compile_c(cand(a), obj, om.get(a, "-O1"), ["-DPS2_FULL_BUILD", f"-DPS2_SELF_{A(a)}"])
        return a, (obj if ok else None, log)

    with ThreadPoolExecutor(max_workers=jobs or min(8, os.cpu_count() or 4)) as ex:
        return dict(ex.map(one, addrs))


@contextmanager
def scratch_dir():
    SCRATCH.mkdir(parents=True, exist_ok=True)
    d = Path(tempfile.mkdtemp(prefix="run_", dir=SCRATCH))
    try:
        yield d
    finally:
        shutil.rmtree(d, ignore_errors=True)


# ----------------------------------------------------------------------------------------------- manifest
def load_manifest(required: bool = True) -> dict:
    if not MANIFEST.exists():
        if required:
            die("no baseline yet: run `readable.py baseline` on a clean tree first")
        return {"meta": {}, "functions": {}}
    return json.loads(MANIFEST.read_text("utf-8"))


def save_manifest_updates(updates: dict[str, dict], meta: dict | None = None, replace: bool = False) -> None:
    with locked(MANIFEST):
        m = {"meta": {}, "functions": {}} if replace else load_manifest(required=False)
        for k, v in updates.items():
            m["functions"].setdefault(k, {}).update(v)
        if meta:
            m["meta"].update(meta)
        tmp = MANIFEST.with_suffix(".tmp")
        tmp.write_text(json.dumps({"meta": m["meta"], "functions": dict(sorted(m["functions"].items()))}, indent=0,
                                  sort_keys=True) + "\n", "utf-8")
        tmp.replace(MANIFEST)


def verify_addrs(addrs: list[int], accept: bool = False, quiet: bool = False) -> tuple[list[int], list[int]]:
    """Recompile `addrs` in a scratch dir and compare with the baseline. Returns (passed, failed)."""
    man = load_manifest()["functions"]
    passed, failed, updates = [], [], {}
    with scratch_dir() as d:
        results = compile_many(addrs, d)
        for a in addrs:
            obj, log = results[a]
            base = man.get(A(a))
            if obj is None:
                failed.append(a)
                first = next((l for l in log.splitlines() if "error" in l.lower()), log.strip()[:200])
                print(f"COMPILE-FAIL {A(a)}: {first[:240]}")
                continue
            ident = obj_identity(obj)
            if base is None:
                failed.append(a)
                print(f"NO-BASELINE  {A(a)} (function missing from the baseline)")
            elif ident == base["obj"] or accept:
                passed.append(a)
                updates[A(a)] = {"obj": ident, "src": src_sha(a)}
                if accept and ident != base["obj"] and not quiet:
                    print(f"ACCEPTED     {A(a)} (object changed; baseline updated)")
                elif not quiet:
                    print(f"PASS         {A(a)}")
            else:
                failed.append(a)
                print(f"FAIL         {A(a)}: compiled object differs from the baseline (code/data/relocations changed)")
    if updates:
        save_manifest_updates(updates)
    return passed, failed


def full_build(output: str) -> tuple[bool, str]:
    p = subprocess.run([sys.executable, str(ROOT / "tools" / "build_full_elf.py"), "--output", output], cwd=ROOT, capture_output=True, text=True)
    out = WORK / output
    if p.returncode != 0 or not out.exists():
        return False, (p.stdout + p.stderr)[-1500:]
    bad = [l for l in p.stdout.splitlines() if "COMPILE FAIL" in l or "Link failed" in l]
    if bad:
        return False, "\n".join(bad[:10])
    return True, sha(out.read_bytes())


# ----------------------------------------------------------------------------------------------- scanning
def scan_all() -> dict[int, dict]:
    """Per-function facts from the sources (canonicalised so callee references are address names)."""
    out = {}
    for a in all_addrs():
        raw = read_text(cand(a))
        canon = names.to_canonical(raw)
        callees = {int(x, 16) for x in CALLEE_RE.findall(re.sub(r"/\*.*?\*/|//[^\n]*", " ", canon, flags=re.S))} - {a}
        body = re.sub(r"/\*.*?\*/|//[^\n]*", " ", names.to_readable(canon), flags=re.S)
        out[a] = {"lines": raw.count("\n") + 1, "naked": "naked" in raw, "callees": callees,
                  "smell": len(SMELL_RE.findall(body))}
    callers: dict[int, set[int]] = {}
    for a, info in out.items():
        for c in info["callees"]:
            callers.setdefault(c, set()).add(a)
    for a, info in out.items():
        info["callers"] = callers.get(a, set())
    return out


def source_identifiers() -> set[str]:
    ids: set[str] = set()
    for a in all_addrs():
        ids |= names.identifiers(read_text(cand(a)))
    for h in (ROOT / "include").rglob("*.h"):
        ids |= names.identifiers(h.read_text("utf-8", errors="ignore"))
    return ids


def validate_name(name: str, used: set[str], idents: set[str]) -> str | None:
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]{1,63}", name):
        return "not a C identifier (2-64 chars: letters, digits, underscore)"
    if name in names.C_KEYWORDS:
        return "C keyword"
    if names.CANON_RE.match(name) or re.fullmatch(r"(?:entry|FUN|sub|LAB|DAT)_[0-9A-Fa-f]+", name):
        return "looks like an address name"
    if name in used:
        return "already used by another map entry"
    if name in idents:
        return "already an identifier in the sources/headers (would be silently remapped everywhere): pick a more specific name"
    return None


# ----------------------------------------------------------------------------------------------- commands
def is_real_name(n: str) -> bool:
    return not re.fullmatch(r"(?:thunk_)?(?:FUN|entry|func|sub|LAB|DAT)_?[0-9A-Fa-f]*", n)


def cmd_init(args) -> int:
    funcs = binary.functions()
    with locked(FMAP):
        rows = {r["original"]: r for r in names.read_rows(FMAP)}
        added = 0
        for addr, fn in sorted(funcs.items()):
            orig = f"func_{A(addr)}"
            real = is_real_name(fn.name)
            r = rows.get(orig)
            if r is None:
                rows[orig] = {"original": orig, "address": f"0x{A(addr)}", "size": str(fn.size),
                              "ghidra_name": fn.name if real else "", "readable": "",
                              "confidence": "sdk" if real else "", "status": "todo", "module": "", "notes": ""}
                added += 1
            else:
                r["size"] = str(fn.size)
                if real and not r["ghidra_name"]:
                    r["ghidra_name"] = fn.name
        names.write_rows(FMAP, list(rows.values()))
    print(f"function map: {len(rows)} rows ({added} new) -> {FMAP.relative_to(ROOT)}")
    return 0


def progress_text(rows: dict, info: dict | None = None) -> str:
    n = len(rows)
    by = {s: 0 for s in STATUSES}
    for r in rows.values():
        by[r["status"] or "todo"] = by.get(r["status"] or "todo", 0) + 1
    named = sum(1 for r in rows.values() if r["readable"])
    sdk_pending = sum(1 for r in rows.values()
                      if r["ghidra_name"] and not r["readable"] and not r["ghidra_name"].startswith("thunk_FUN_"))
    lines = [f"- Updated: {datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M')} UTC",
             f"- Functions: {n} | with a readable name: {named} ({100*named/max(n,1):.1f}%) | "
             f"SDK names not yet applied: {sdk_pending}",
             "- Body status: " + ", ".join(f"{s}={by.get(s, 0)}" for s in STATUSES)]
    if info:
        smell_total = sum(i["smell"] for i in info.values())
        asm = sum(1 for i in info.values() if i["naked"])
        done_smell = sum(info[int(r["address"], 16)]["smell"] for r in rows.values()
                         if r["status"] in ("cleaned", "done") and int(r["address"], 16) in info)
        lines.append(f"- Decompiler-smell tokens left (lower is better): {smell_total} across {len(info)} files; "
                     f"{asm} naked-asm functions (rename/comment only); smell inside cleaned/done: {done_smell}")
    mods: dict[str, int] = {}
    for r in rows.values():
        if r["module"]:
            mods[r["module"]] = mods.get(r["module"], 0) + 1
    if mods:
        lines.append("- Modules tagged: " + ", ".join(f"{k}={v}" for k, v in sorted(mods.items(), key=lambda kv: -kv[1])[:12]))
    return "\n".join(lines)


def cmd_status(args) -> int:
    rows = load_rows()
    txt = progress_text(rows, scan_all())
    print(txt)
    if args.write:
        body = PROGRESS_MD.read_text("utf-8") if PROGRESS_MD.exists() else ""
        block = f"{MARK_BEGIN}\n{txt}\n{MARK_END}"
        if MARK_BEGIN in body and MARK_END in body:
            body = re.sub(re.escape(MARK_BEGIN) + ".*?" + re.escape(MARK_END), lambda m: block, body, flags=re.S)
        else:
            body += ("\n" if body else "") + "## Progress (auto)\n" + block + "\n"
        PROGRESS_MD.write_text(body, "utf-8")
        print(f"(written to {PROGRESS_MD.relative_to(ROOT)})")
    return 0


def ready_fraction(info: dict, rows: dict, a: int) -> float:
    cs = [c for c in info[a]["callees"] if f"func_{A(c)}" in rows]
    return 1.0 if not cs else sum(1 for c in cs if rows[f"func_{A(c)}"]["readable"]) / len(cs)


def cmd_next(args) -> int:
    rows, info = load_rows(), scan_all()
    picks = []
    for orig, r in rows.items():
        a = int(r["address"], 16)
        if a not in info or (r["status"] or "todo") != args.status:
            continue
        if args.kind != "any" and (info[a]["naked"] != (args.kind == "asm")):
            continue
        if args.module and r["module"] != args.module:
            continue
        if not args.include_noted and "NOT named" in (r["notes"] or ""):
            continue  # parked: looked at, purpose unproven
        picks.append((a, r))
    keys = {"ready": lambda p: (-ready_fraction(info, rows, p[0]), -len(info[p[0]]["callers"]), info[p[0]]["lines"]),
            "fanin": lambda p: (-len(info[p[0]]["callers"]), info[p[0]]["lines"]),
            "small": lambda p: (info[p[0]]["lines"], -len(info[p[0]]["callers"])),
            "smell": lambda p: (-info[p[0]]["smell"], info[p[0]]["lines"])}
    picks.sort(key=keys[args.order])
    print(f"{'ADDR':8}  {'readable':28} {'lines':>5} {'smell':>5} {'callers':>7} {'ready':>5}  kind  status  module")
    for a, r in picks[: args.n]:
        i = info[a]
        print(f"{A(a)}  {(r['readable'] or '-')[:28]:28} {i['lines']:5d} {i['smell']:5d} {len(i['callers']):7d} "
              f"{ready_fraction(info, rows, a):5.2f}  {'asm ' if i['naked'] else 'c   '}  {r['status'] or 'todo':6}  {r['module']}")
    print(f"({len(picks)} candidates; order={args.order})")
    return 0


def first_comment(text: str) -> str:
    m = re.search(r"/\*.*?\*/", text, re.S)
    return m.group(0) if m else ""


def cmd_show(args) -> int:
    rows, info = load_rows(), scan_all()
    a = parse_addr(args.addr)
    r = row_of(rows, a)
    i = info.get(a)
    print(f"{r['original']}  {r['address']}  size={r['size']}  readable={r['readable'] or '-'}  ghidra={r['ghidra_name'] or '-'}")
    print(f"status={r['status']}  confidence={r['confidence'] or '-'}  module={r['module'] or '-'}  notes={r['notes'] or '-'}")
    print(f"source: {cand(a).relative_to(ROOT)}  lines={i['lines']}  smell={i['smell']}  kind={'asm' if i['naked'] else 'c'}")
    for tag, hint in (("ghidra hint", WORK / "ghidra" / f"{A(a)}.c"), ("difftest samples", WORK / "difftest" / A(a)),
                      ("asm", WORK / "obj" / f"{A(a)}.s")):
        print(f"{tag}: {hint.relative_to(ROOT)} {'(exists)' if hint.exists() else '(missing)'}")
    fmt = lambda c: f"{label(rows[f'func_{A(c)}'])}[{rows[f'func_{A(c)}']['status'] or 'todo'}]" if f"func_{A(c)}" in rows else f"func_{A(c)}"
    print("callers:", ", ".join(fmt(c) for c in sorted(i["callers"])[:25]) or "-", "..." if len(i["callers"]) > 25 else "")
    print("callees:", ", ".join(fmt(c) for c in sorted(i["callees"])) or "-")
    print("doc comment:", first_comment(read_text(cand(a)))[:600] or "-")
    return 0


def cmd_brief(args) -> int:
    """Several functions at once from ONE scan of the sources (each `show` / `callers` call rescans all 2172 files, ~10 s):
    name, status, opt level, size, smell, callers (count + first few), callees, then the source without includes / blank
    lines, cut to --lines. The workhorse for reading a whole address window."""
    rows, info = load_rows(), scan_all()
    om = opt_map()
    name = lambda c: label(rows[f"func_{A(c)}"]) if f"func_{A(c)}" in rows else f"func_{A(c)}"
    for x in args.addrs:
        a = parse_addr(x)
        r = row_of(rows, a)
        i = info[a]
        print(f"######## {A(a)} {r['readable'] or '-'} [{r['status'] or 'todo'}] size={r['size']} opt={om.get(a, '-O1')} smell={i['smell']} "
              f"lines={i['lines']} callers={len(i['callers'])}: {' '.join(name(c) for c in sorted(i['callers'])[:6])}"
              f" | callees: {' '.join(name(c) for c in sorted(i['callees'])[:10]) or '-'}")
        if r["notes"]:
            print(f"notes: {r['notes'][:200]}")
        text = read_text(cand(a))
        body = [l for l in text.splitlines() if l.strip() and not l.startswith("#include") and not re.match(r"\s*\* 0x", l)]
        for l in body[: args.lines]:
            print(l[:150])
    return 0


def cmd_callers(args, which: str = "callers") -> int:
    rows, info = load_rows(), scan_all()
    a = parse_addr(args.addr)
    for c in sorted(info[a][which]):
        r = rows.get(f"func_{A(c)}")
        print(f"{A(c)}  {label(r) if r else '?'}")
    return 0


def cmd_set(args) -> int:
    a = parse_addr(args.addr)
    if args.status and args.status not in STATUSES:
        die(f"status must be one of {STATUSES}")
    if args.confidence is not None and args.confidence not in CONFIDENCES:
        die(f"confidence must be one of {CONFIDENCES[1:]}")
    if args.status in ("cleaned", "done") and not args.no_verify:
        passed, failed = verify_addrs([a], quiet=True)
        if failed:
            die(f"refusing to mark {A(a)} {args.status}: the compiled object differs from the baseline (run verify)", 1)
    with locked(FMAP):
        rows = load_rows()
        r = row_of(rows, a)
        for k, v in (("status", args.status), ("module", args.module), ("confidence", args.confidence)):
            if v is not None:
                r[k] = v
        if args.note:
            r["notes"] = (r["notes"] + " | " if r["notes"] else "") + args.note
        names.write_rows(FMAP, list(rows.values()))
    print(f"{r['original']}: status={r['status']} module={r['module'] or '-'} confidence={r['confidence'] or '-'}")
    return 0


BOM = chr(0xFEFF)
DATA_RE = re.compile(r"^D_[0-9A-Fa-f]{8}$")
DATA_TOKEN_RE = re.compile(r"\bD_([0-9A-Fa-f]{8})\b")


def parse_target(s: str) -> tuple[str, int]:
    """'D_00228887' -> data symbol; 'func_0012DF70' / '0x0012DF70' / '0012DF70' -> function. Returns (original, address)."""
    s = s.strip()
    if DATA_RE.match(s):
        return f"D_{int(s[2:], 16):08X}", int(s[2:], 16)
    a = parse_addr(s)
    return f"func_{A(a)}", a


def load_all_rows() -> dict[str, dict]:
    rows = {r["original"]: r for r in names.read_rows(FMAP)}
    rows.update({r["original"]: r for r in names.read_rows(names.DATA_MAP)})
    return rows


def save_all_rows(rows: dict) -> None:
    names.write_rows(FMAP, [r for r in rows.values() if r["original"].startswith("func_")])
    data = [r for r in rows.values() if r["original"].startswith("D_")]
    if data or names.DATA_MAP.exists():
        names.write_rows(names.DATA_MAP, data)


def annotate_extern(text: str, orig: str, new: str) -> str:
    """`extern ... new(...);` / `extern T new[];` gets a trailing `/* func_XXXXXXXX */` so the address name stays greppable."""
    if orig.startswith("func_"):
        pat = re.compile(r"(?m)^([ \t]*extern\b[^\n]*\b" + re.escape(new) + r"\s*\([^\n]*\)\s*;)[ \t]*$")
    else:
        pat = re.compile(r"(?m)^([ \t]*extern\b[^\n]*\b" + re.escape(new) + r"(?:\[[^\]\n]*\])*\s*;)[ \t]*$")
    return pat.sub(lambda m: f"{m.group(1)} /* {orig} */", text)


def unannotate_extern(text: str, orig: str) -> str:
    return re.sub(r"(?m)^([ \t]*extern\b[^\n]*;)[ \t]*/\* " + re.escape(orig) + r" \*/[ \t]*$", r"\1", text)


def apply_renames(entries: list[dict], verify: bool = True) -> int:
    """entries: {target, name ('' = revert), confidence, module, note}; target is an address / func_X / D_X.
    Atomic: the map files and every source are restored if the verification gate fails."""
    if verify:
        load_manifest()  # fails early when there is no baseline
    with locked(FMAP):
        rows = load_all_rows()
        old_func_map = FMAP.read_bytes()
        old_data_map = names.DATA_MAP.read_bytes() if names.DATA_MAP.exists() else None
        used = {r["readable"] for r in rows.values() if r["readable"]} | set(rows)
        idents = source_identifiers()
        table, changed = {}, []
        for e in entries:
            orig, addr = parse_target(e["target"])
            r = rows.get(orig)
            if r is None:
                if not orig.startswith("D_"):
                    die(f"no row for {orig} in the function map")
                r = rows[orig] = {"original": orig, "address": f"0x{addr:08X}", "size": "", "ghidra_name": "", "readable": "",
                                  "confidence": "", "status": "todo", "module": "", "notes": ""}
            old, new = r["readable"], e["name"]
            if new == old:
                continue
            if new:
                err = validate_name(new, used - {old}, idents - ({old} if old else set()))
                if err:
                    print(f"SKIP {orig} -> {new}: {err}")
                    if orig in rows and not old and orig.startswith("D_") and not r["ghidra_name"]:
                        rows.pop(orig, None)
                    continue
                used.add(new)
            used.discard(old)
            table[orig] = new or orig
            if old:
                table[old] = new or orig
            r["readable"] = new
            if e.get("confidence") is not None:
                r["confidence"] = e["confidence"]
            if e.get("module"):
                r["module"] = e["module"]
            if e.get("note"):
                r["notes"] = (r["notes"] + " | " if r["notes"] else "") + e["note"]
            if new and (r["status"] or "todo") == "todo":
                r["status"] = "named"
            elif not new and r["status"] == "named":
                r["status"] = "todo"  # a reverted name leaves nothing to call "named"
            changed.append((addr, orig, new))
        if not changed:
            print("nothing to rename")
            return 0

        # 1. rename source files on disk when their path is under src/
        moved: list[tuple[Path, Path]] = []
        for addr, orig, new in changed:
            if not orig.startswith("func_"):
                continue
            r = rows[orig]
            rel = (r.get("path") or "").strip()
            if rel:
                old_p = ROOT / rel
                new_stem = new or orig
                new_p = old_p.with_name(f"{new_stem}.c")
                if old_p.exists() and new_p != old_p:
                    old_p.rename(new_p)
                    moved.append((old_p, new_p))
                    r["path"] = new_p.relative_to(ROOT).as_posix()

        # 2. map first (compile_c maps readable->canonical through it; canonical names always compile)
        save_all_rows(rows)
        names._load.cache_clear()
        # 3. rewrite every source that mentions any renamed symbol
        originals: dict[Path, str] = {}
        touched: list[int] = []
        for a in all_addrs():
            p = cand(a)
            text = read_text(p)
            new_text = names.substitute(text, table)
            for addr, orig, new in changed:
                if new:
                    new_text = annotate_extern(new_text, orig, new)
                    if orig.startswith("func_") and a == addr and "@orig" not in new_text:
                        bom = BOM if new_text.startswith(BOM) else ""
                        new_text = f"{bom}/* @orig {orig} 0x{A(addr)} */\n" + new_text[len(bom):]
                else:
                    new_text = unannotate_extern(new_text, orig)
            if new_text != text:
                originals[p] = text
                write_text(p, new_text)
                touched.append(a)
        print(f"renamed {len(changed)} symbol(s) in {len(touched)} source file(s)")

        # 4. gate
        if verify and touched:
            passed, failed = verify_addrs(touched, quiet=True)
            if failed:
                for p, text in originals.items():
                    write_text(p, text)
                for old_p, new_p in reversed(moved):
                    if new_p.exists():
                        new_p.rename(old_p)
                FMAP.write_bytes(old_func_map)
                if old_data_map is None:
                    names.DATA_MAP.unlink(missing_ok=True)
                else:
                    names.DATA_MAP.write_bytes(old_data_map)
                names._load.cache_clear()
                print(f"GATE FAILED for {len(failed)} file(s): sources and maps restored. Nothing was renamed.", file=sys.stderr)
                return 1
            print(f"gate: {len(passed)} object(s) identical to the baseline")
        for addr, orig, new in changed:
            print(f"  {orig} -> {new or '(address name)'}")
    return 0


def cmd_rename(args) -> int:
    name = "" if args.name == "-" else args.name
    return apply_renames([{"target": args.target, "name": name, "confidence": args.confidence,
                           "module": args.module, "note": args.note}], verify=not args.no_verify)


def cmd_rename_batch(args) -> int:
    entries = []
    for line in Path(args.file).read_text("utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        f = next(csv.reader([line], skipinitialspace=True))
        f += [""] * (5 - len(f))
        entries.append({"target": f[0], "name": "" if f[1] == "-" else f[1].strip(),
                        "confidence": f[2].strip() or None, "module": f[3].strip(), "note": f[4].strip()})
    return apply_renames(entries, verify=not args.no_verify)


def cmd_globals(args) -> int:
    """Most-referenced global data symbols that still have an address name (name these early: they are everywhere)."""
    from collections import Counter
    rows = load_all_rows()
    refs, files, decl = Counter(), Counter(), {}
    for a in all_addrs():
        text = names.to_canonical(re.sub(r"/\*.*?\*/|//[^\n]*", " ", read_text(cand(a)), flags=re.S))
        found = Counter(m.group(0) for m in DATA_TOKEN_RE.finditer(text))
        for k, c in found.items():
            refs[k] += c
            files[k] += 1
            if k not in decl:
                m = re.search(r"extern[^;\n]*\b" + k + r"\b[^;\n]*;", text)
                decl[k] = m.group(0) if m else ""
    todo = [k for k in files if not (rows.get(k) or {}).get("readable")]
    todo.sort(key=lambda k: (-files[k], -refs[k]))
    print(f"{len(todo)} unnamed D_ symbols referenced from code ({len(files) - len(todo)} named)")
    print(f"{'symbol':14} {'files':>5} {'refs':>5}  declaration")
    for k in todo[: args.n]:
        print(f"{k:14} {files[k]:5d} {refs[k]:5d}  {decl[k][:90]}")
    return 0


def cmd_baseline(args) -> int:
    if MANIFEST.exists() and not args.force:
        die("baseline exists; use --force to re-record it (only on a tree whose behaviour you accept as the new reference)")
    addrs = all_addrs()
    t0 = time.time()
    with scratch_dir() as d:
        results = compile_many(addrs, d)
        bad = [A(a) for a, (o, _) in results.items() if o is None]
        if bad:
            die(f"{len(bad)} function(s) do not compile, cannot baseline: {bad[:10]}")
        updates = {A(a): {"obj": obj_identity(results[a][0]), "src": src_sha(a)} for a in addrs}
    meta = {"created": datetime.now(timezone.utc).isoformat(timespec="seconds"), "functions": len(addrs)}
    head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True)
    meta["git_head"] = head.stdout.strip()
    print(f"hashed {len(addrs)} objects in {time.time() - t0:.0f}s")
    if not args.no_full:
        ok, res = full_build("_readable_baseline.elf")
        if not ok:
            die(f"full build failed: {res}")
        meta["full_elf_sha256"] = res
        print(f"full ELF sha256 {res}")
    save_manifest_updates(updates, meta, replace=True)
    print(f"baseline written -> {MANIFEST.relative_to(ROOT)}")
    return 0


def cmd_verify(args) -> int:
    rc = 0
    if args.addrs or args.all or not args.full:
        man = load_manifest()["functions"]
        if args.addrs:
            addrs = [parse_addr(x) for x in args.addrs]
        elif args.all:
            addrs = all_addrs()
        else:  # --changed (default): sources that differ from the last verified revision
            addrs = [a for a in all_addrs() if A(a) not in man or man[A(a)]["src"] != src_sha(a)]
        if not addrs and not args.full:
            print("nothing changed since the last verified revision")
        else:
            passed, failed = verify_addrs(addrs, accept=args.accept, quiet=len(addrs) > 25)
            print(f"verify: {len(passed)} pass, {len(failed)} fail ({len(addrs)} checked)")
            rc = 1 if failed else 0
    if args.full:
        base = load_manifest()["meta"].get("full_elf_sha256")
        if not base:
            die("baseline has no full ELF hash (re-run baseline without --no-full)")
        ok, res = full_build("_readable_verify.elf")
        if not ok:
            print(f"FULL BUILD FAILED: {res}")
            return 1
        if res == base:
            print(f"FULL ELF IDENTICAL ({res[:16]}...)")
        else:
            print(f"FULL ELF DIFFERS: {res} != baseline {base}")
            rc = 1
    return rc


def cmd_check(args) -> int:
    rows = load_rows()
    funcs = binary.functions()
    problems = 0
    seen: dict[str, str] = {}
    for orig, r in rows.items():
        if int(r["address"], 16) not in funcs or orig != f"func_{A(int(r['address'], 16))}":
            print(f"row {orig}: address/original mismatch")
            problems += 1
        rd = r["readable"]
        if rd:
            if rd in seen:
                print(f"duplicate readable name {rd}: {seen[rd]} and {orig}")
                problems += 1
            seen[rd] = orig
            err = validate_name(rd, set(), set())
            if err and "identifier in the sources" not in err:
                print(f"{orig}: readable name {rd!r}: {err}")
                problems += 1
        if (r["status"] or "todo") not in STATUSES:
            print(f"{orig}: bad status {r['status']!r}")
            problems += 1
    stale = 0
    for a in all_addrs():
        text = re.sub(r"/\*.*?\*/|//[^\n]*", " ", read_text(cand(a)), flags=re.S)
        for m in CALLEE_RE.finditer(text):
            r = rows.get(f"func_{m.group(1).upper()}")
            if r and r["readable"]:
                stale += 1
    print(f"{stale} reference(s) in code still use an address name although a readable name exists "
          f"(harmless; `rename ADDR NAME` re-applies)")
    print(f"check: {problems} problem(s)")
    return 1 if problems else 0


def cmd_sdk_names(args) -> int:
    rows = load_rows()
    idents = source_identifiers()
    used = {r["readable"] for r in rows.values() if r["readable"]} | set(rows)
    todo = []
    for orig, r in sorted(rows.items(), key=lambda kv: int(kv[1]["address"], 16)):
        # thunk_FUN_<addr> is Ghidra's auto-name for a jump stub: it names the *target's address*, not a role, and goes
        # stale as soon as the target is named. Not an identity, so never proposed as a readable name.
        if r["ghidra_name"] and not r["readable"] and not r["ghidra_name"].startswith("thunk_FUN_"):
            err = validate_name(r["ghidra_name"], used, idents)
            todo.append((int(r["address"], 16), r["ghidra_name"], err))
    ok = [t for t in todo if not t[2]]
    if not args.apply:
        for a, n, err in todo:
            print(f"{A(a)}  {n}  {'OK' if not err else 'BLOCKED: ' + err}")
    print(f"{len(todo)} SDK-named functions without a readable name; {len(ok)} can be applied, {len(todo) - len(ok)} blocked")
    if args.apply:
        return apply_renames([{"target": f"func_{A(a)}", "name": n, "confidence": "sdk", "module": "", "note": ""} for a, n, _ in ok[: args.apply]],
                             verify=not args.no_verify)
    return 0


# ----------------------------------------------------------------------------------------------- unattended mode
STOP_FILE = MEM / "READABILITY_STOP"
AUTO_STATE = MEM / "readability_auto.json"
MAX_FAILING_TICKS = 3      # consecutive ticks that end with a failing gate / map check / proto_lint change
FULL_VERIFY_EVERY = 3      # ticks between full-ELF comparisons


def _norm_for_foreign(text: str) -> str:
    """Canonical names, no banner / extern annotations / comments / whitespace: what is left is the code itself."""
    text = text.lstrip(BOM).replace("\r\n", "\n")
    text = re.sub(r"^/\* @orig func_[0-9A-Fa-f]{8} 0x[0-9A-Fa-f]{8} \*/\n", "", text, flags=re.M)
    text = names.to_canonical(text)
    text = re.sub(r"[ \t]*/\* (?:func|D)_[0-9A-Fa-f]{8} \*/[ \t]*$", "", text, flags=re.M)
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)
    return re.sub(r"\s+", "", text)


def cmd_foreign(args) -> int:
    """Files whose code differs from git HEAD beyond readability edits (renames, comments, the @orig banner).

    `git status` cannot tell: every rename marks a file modified. The reference is candidate.pre_readable.c when it exists
    (the file right after the renames, before body edits), otherwise the current file. An empty list means nothing
    outside this phase is uncommitted and every file may be edited."""
    top = subprocess.run(["git", "rev-parse", "--show-toplevel"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    if not top:
        die("not a git repository")
    if args.addrs:
        paths = [cand(parse_addr(x)) for x in args.addrs]
    else:
        out = subprocess.run(["git", "diff", "--name-only", "HEAD", "--", "src/", "work/*/candidate.c"], cwd=ROOT,
                             capture_output=True, text=True).stdout.split()
        paths = [Path(top) / rel for rel in out if (Path(top) / rel).exists()]
    foreign = []
    for p in paths:
        rel = p.resolve().relative_to(Path(top).resolve()).as_posix()
        head = subprocess.run(["git", "show", f"HEAD:{rel}"], cwd=top, capture_output=True)
        if head.returncode != 0:
            continue  # new file, nothing to compare with
        pre = p.with_name("candidate.pre_readable.c")
        cur = read_text(pre if pre.exists() else p)
        if _norm_for_foreign(cur) != _norm_for_foreign(head.stdout.decode("utf-8", "replace")):
            foreign.append(p.parent.name)
    if foreign:
        print(f"{len(foreign)} file(s) differ from HEAD beyond renames/comments (foreign change, or a body edit without "
              f"candidate.pre_readable.c): {' '.join(foreign)}")
        return 1
    print(f"no foreign changes ({len(paths)} file(s) compared with HEAD)")
    return 0


def cmd_clusters(args) -> int:
    """Address windows ranked as work units (subsystems are contiguous: text 0x128..0x12C, heap 0x120..0x121)."""
    rows, info = load_rows(), scan_all()
    groups: dict[int, dict] = {}
    for r in rows.values():
        a = int(r["address"], 16)
        if a not in info:
            continue
        g = groups.setdefault(a // args.window, {"todo": [], "parked": [], "named": 0, "cleaned": 0, "done": 0})
        st = r["status"] or "todo"
        if st == "todo":
            g["parked" if "NOT named" in (r["notes"] or "") else "todo"].append(a)
        else:
            g[st] += 1
    ranked = []
    for w, g in groups.items():
        if len(g["todo"]) < args.min_todo:
            continue
        total = len(g["todo"]) + len(g["parked"]) + g["named"] + g["cleaned"] + g["done"]
        momentum = (g["named"] + g["cleaned"] + g["done"]) / max(total, 1)
        fan = sum(len(info[a]["callers"]) for a in g["todo"])
        ranked.append((fan * (1 + 2 * momentum), w, g, fan, sum(info[a]["smell"] for a in g["todo"])))
    ranked.sort(key=lambda x: -x[0])
    print(f"{'window':>10} {'todo':>4} {'named':>5} {'clean':>5} {'done':>4} {'parked':>6} {'fan-in':>6} {'smell':>5}  top todo (callers)")
    for _, w, g, fan, smell in ranked[: args.n]:
        top = sorted(g["todo"], key=lambda a: -len(info[a]["callers"]))[:5]
        print(f"{A(w * args.window):>10} {len(g['todo']):4d} {g['named']:5d} {g['cleaned']:5d} {g['done']:4d} {len(g['parked']):6d} "
              f"{fan:6d} {smell:5d}  " + " ".join(f"{A(a)}({len(info[a]['callers'])})" for a in top))
    print(f"({len(ranked)} windows of 0x{args.window:X} bytes with >= {args.min_todo} todo functions; parked = notes say NOT named)")
    return 0


def _auto_state() -> dict:
    st = {"ticks": 0, "consecutive_failures": 0, "last_full_tick": 0, "failing": [], "proto_lint": None,
          "last_begin": "", "last_end": "", "last_result": ""}
    if AUTO_STATE.exists():
        st.update(json.loads(AUTO_STATE.read_text("utf-8")))
    return st


def _save_auto(st: dict) -> None:
    AUTO_STATE.write_text(json.dumps(st, indent=1) + "\n", "utf-8")


def _proto_lint_summary() -> list | None:
    p = subprocess.run([sys.executable, "proto_lint.py", "--quiet"], cwd=ROOT, capture_output=True, text=True)
    m = re.search(r"summary: (\{.*?\}) callers affected: (\d+)", p.stdout)
    if not m:
        return None
    return [m.group(1), int(m.group(2))]


def _stop(reason: str) -> None:
    STOP_FILE.write_text(f"{datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M UTC')}  {reason}\n", "utf-8")


def cmd_guard(args) -> int:
    """Safety rails for an unattended loop (the `/readable-c auto` skill mode).

      guard begin    exit 0 = GO (prints the tick number and any failure left from the last tick), exit 3 = STOP
      guard end      per-file gate on everything changed, map check, proto_lint comparison, and every 3rd tick the
                     full-ELF comparison. 0 = all good, 1 = problems (fix them first next tick; 3 failing ticks in a
                     row stop the loop), 2 = hard stop (full ELF differs / full build fails: needs a human)
      guard status   print the state;  guard reset   clear the STOP file and the failure counters (for a human)
    The loop also stops when memory/READABILITY_STOP exists: create it yourself to pause the loop. Optional cap: set
    "max_ticks": N in memory/readability_auto.json (0 or absent = unlimited)."""
    st = _auto_state()
    now = datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M")
    if args.mode == "status":
        print(json.dumps(st, indent=1))
        print("STOP file: " + (STOP_FILE.read_text("utf-8").strip() if STOP_FILE.exists() else "none"))
        return 0
    if args.mode == "reset":
        STOP_FILE.unlink(missing_ok=True)
        st.update({"consecutive_failures": 0, "failing": []})
        _save_auto(st)
        print("guard reset: STOP file removed, failure counters cleared")
        return 0
    if args.mode == "begin":
        if STOP_FILE.exists():
            print("STOP: " + STOP_FILE.read_text("utf-8").strip())
            return 3
        if st["consecutive_failures"] >= MAX_FAILING_TICKS:
            _stop(f"{st['consecutive_failures']} consecutive ticks ended with a failing gate: {' '.join(st['failing'])}")
            print("STOP: " + STOP_FILE.read_text("utf-8").strip())
            return 3
        cap = int(st.get("max_ticks") or 0)
        if cap and st["ticks"] >= cap:
            print(f"STOP: tick cap reached ({st['ticks']}/{cap}); raise or clear max_ticks in {AUTO_STATE.name} to continue")
            return 3
        st["ticks"] += 1
        st["last_begin"] = now
        _save_auto(st)
        msg = f"GO tick {st['ticks']}"
        if st["failing"]:
            msg += f" | FIX FIRST (still failing from the last tick): {' '.join(st['failing'])}"
        print(msg)
        return 0

    # ---- end of tick
    problems: list[str] = []
    man = load_manifest()["functions"]
    changed = [a for a in all_addrs() if A(a) not in man or man[A(a)]["src"] != src_sha(a)]
    failed: list[int] = []
    if changed:
        _, failed = verify_addrs(changed, quiet=True)
        print(f"guard: {len(changed) - len(failed)}/{len(changed)} changed object(s) identical to the baseline")
    if failed:
        problems.append(f"{len(failed)} object(s) differ from the baseline: {' '.join(A(a) for a in failed[:15])}")
    if cmd_check(argparse.Namespace()):
        problems.append("map check reports problems (run `readable.py check`)")
    pl = _proto_lint_summary()
    if st["proto_lint"] is None:
        st["proto_lint"] = pl
    elif pl != st["proto_lint"]:
        problems.append(f"proto_lint changed: {st['proto_lint']} -> {pl}")
    hard = ""
    if not failed and (args.full or st["ticks"] - st["last_full_tick"] >= FULL_VERIFY_EVERY):
        base = load_manifest()["meta"].get("full_elf_sha256")
        ok, res = full_build("_readable_verify.elf")
        if not ok:
            hard = f"full build failed: {str(res)[:300]}"
        elif res != base:
            hard = f"FULL ELF DIFFERS ({res[:16]}... != baseline {str(base)[:16]}...) although every object passed"
        else:
            st["last_full_tick"] = st["ticks"]
            print(f"guard: FULL ELF IDENTICAL ({res[:16]}...)")
    st["last_end"] = now
    st["failing"] = [A(a) for a in failed]
    if hard:
        st["last_result"] = "HARD STOP: " + hard
        _stop(hard)
        _save_auto(st)
        print("HARD STOP: " + hard)
        return 2
    if problems:
        st["consecutive_failures"] += 1
        st["last_result"] = "; ".join(problems)
        _save_auto(st)
        print(f"guard: PROBLEMS ({st['consecutive_failures']}/{MAX_FAILING_TICKS} failing ticks in a row): {st['last_result']}")
        return 1
    st["consecutive_failures"] = 0
    st["last_result"] = "ok"
    _save_auto(st)
    cmd_status(argparse.Namespace(write=True))
    print("guard: OK")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("init").set_defaults(fn=cmd_init)
    p = sub.add_parser("status"); p.add_argument("--write", action="store_true"); p.set_defaults(fn=cmd_status)
    p = sub.add_parser("next")
    p.add_argument("n", nargs="?", type=int, default=10)
    p.add_argument("--kind", choices=("c", "asm", "any"), default="any")
    p.add_argument("--status", default="todo", choices=STATUSES)
    p.add_argument("--module", default="")
    p.add_argument("--order", choices=("ready", "fanin", "small", "smell"), default="ready")
    p.add_argument("--include-noted", action="store_true", help="also list functions parked with a 'NOT named' note")
    p.set_defaults(fn=cmd_next)
    p = sub.add_parser("show"); p.add_argument("addr"); p.set_defaults(fn=cmd_show)
    p = sub.add_parser("brief"); p.add_argument("addrs", nargs="+"); p.add_argument("--lines", type=int, default=40); p.set_defaults(fn=cmd_brief)
    p = sub.add_parser("callers"); p.add_argument("addr"); p.set_defaults(fn=lambda a: cmd_callers(a, "callers"))
    p = sub.add_parser("callees"); p.add_argument("addr"); p.set_defaults(fn=lambda a: cmd_callers(a, "callees"))
    p = sub.add_parser("rename"); p.add_argument("target"); p.add_argument("name")
    p.add_argument("--confidence", choices=CONFIDENCES[1:]); p.add_argument("--module", default=""); p.add_argument("--note", default="")
    p.add_argument("--no-verify", action="store_true"); p.set_defaults(fn=cmd_rename)
    p = sub.add_parser("rename-batch"); p.add_argument("file"); p.add_argument("--no-verify", action="store_true")
    p.set_defaults(fn=cmd_rename_batch)
    p = sub.add_parser("set"); p.add_argument("addr"); p.add_argument("--status"); p.add_argument("--module")
    p.add_argument("--confidence"); p.add_argument("--note"); p.add_argument("--no-verify", action="store_true")
    p.set_defaults(fn=cmd_set)
    p = sub.add_parser("baseline"); p.add_argument("--force", action="store_true"); p.add_argument("--no-full", action="store_true")
    p.set_defaults(fn=cmd_baseline)
    p = sub.add_parser("verify"); p.add_argument("addrs", nargs="*"); p.add_argument("--changed", action="store_true")
    p.add_argument("--all", action="store_true"); p.add_argument("--full", action="store_true")
    p.add_argument("--accept", action="store_true", help="a deliberate behaviour/codegen change: re-record the object hash")
    p.set_defaults(fn=cmd_verify)
    sub.add_parser("check").set_defaults(fn=cmd_check)
    p = sub.add_parser("globals"); p.add_argument("n", nargs="?", type=int, default=30); p.set_defaults(fn=cmd_globals)
    p = sub.add_parser("foreign"); p.add_argument("addrs", nargs="*"); p.set_defaults(fn=cmd_foreign)
    p = sub.add_parser("clusters"); p.add_argument("n", nargs="?", type=int, default=12)
    p.add_argument("--window", type=lambda s: int(s, 16), default=0x800, help="window size in bytes (hex, default 800)")
    p.add_argument("--min-todo", type=int, default=3); p.set_defaults(fn=cmd_clusters)
    p = sub.add_parser("guard"); p.add_argument("mode", choices=("begin", "end", "status", "reset"))
    p.add_argument("--full", action="store_true", help="(end) force the full-ELF comparison now"); p.set_defaults(fn=cmd_guard)
    p = sub.add_parser("sdk-names"); p.add_argument("--apply", type=int, default=0); p.add_argument("--no-verify", action="store_true")
    p.set_defaults(fn=cmd_sdk_names)
    args = ap.parse_args()
    return args.fn(args) or 0


if __name__ == "__main__":
    sys.exit(main())
