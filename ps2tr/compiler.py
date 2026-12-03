"""The project's compiler: ps2dev GCC (mips64r5900el-ps2-elf) building native R5900 EABI.

EABI is the original game's calling convention, so translated C and original MIPS call each other directly (no
argument adapters). Two fixes make GCC's output behave like the original code:
  * gcc_src.fix_float_literals: decimal float literals become exact hex floats (GCC's R5900 float format rounds
    decimal constants toward zero, one ULP below the IEEE-nearest value the game uses);
  * gcc_stack.fix_asm: every stack frame is a multiple of 16 bytes (GCC's EABI only keeps 8; original code saves
    128-bit registers with `sq`, which ignores the low address bits).

build() links one function at an address (original address for the static byte compare, a scratch address for
in-emulator tests); build_full_elf.py and difftest.py use compile_c()/assemble()/link() directly.
"""
import os
import re
import subprocess
from dataclasses import dataclass, field
from pathlib import Path

from elftools.elf.elffile import ELFFile

from . import ROOT, gcc_src, gcc_stack, load_config, names

SYM_RE = re.compile(r"^(?:func|D)_([0-9A-Fa-f]{8})$")
GP_BASE = 0x001F16F0          # game _gp: D_0000xxxx / D_FFFFxxxx symbols are $gp-relative offsets
DISCARD = "/DISCARD/ : { *(.eh_frame*) *(.MIPS.abiflags) *(.reginfo) *(.gnu.attributes) *(.pdr) *(.comment) *(.mdebug*) }"


@dataclass
class BuildResult:
    ok: bool
    code: bytes = b""
    log: str = ""
    opt: str = ""
    symbol_addr: int = 0
    segments: list = field(default_factory=list)  # [(vaddr, bytes)] all PT_LOAD of linked image


def _cfg() -> dict:
    return load_config()["compiler"]


def gcc(*args: str) -> subprocess.CompletedProcess:
    exe = Path(_cfg()["gcc"])
    env = dict(os.environ, PATH=str(exe.parent) + os.pathsep + os.environ.get("PATH", ""))
    return subprocess.run([str(exe), *args], capture_output=True, text=True, env=env)


def flags() -> list[str]:
    return list(_cfg()["flags"])


def norm_opt(opt: str) -> str:
    return opt if opt in _cfg()["opt_levels"] else "-O2"


def deps_mtime() -> float:
    """Newest input that changes every object (config, shared headers, the fix passes)."""
    files = [ROOT / "config.toml", *(ROOT / "include").rglob("*.h"),
             *(Path(__file__).parent / n for n in ("compiler.py", "gcc_src.py", "gcc_stack.py"))]
    return max(p.stat().st_mtime for p in files if p.exists())


def compile_c(src: Path, obj: Path, opt: str, defines: list[str] | tuple = ()) -> tuple[bool, str]:
    """C -> .o through assembly, applying both fixes. Leaves obj.c (preprocessed literals) and obj.s next to obj.

    Readable identifiers (symbols/*_map.csv) are mapped back to func_XXXXXXXX / D_XXXXXXXX first (ps2tr/names.py),
    so renaming never changes a symbol the linker or the tools see."""
    psrc, asm = obj.with_suffix(".c"), obj.with_suffix(".s")
    psrc.write_text(gcc_src.fix_float_literals(names.to_canonical(src.read_text("utf-8", errors="ignore"))), "utf-8")
    p = gcc(*flags(), norm_opt(opt), "-ffunction-sections", "-fdata-sections", "-iquote", str(src.parent),
            "-I", str(ROOT / "include"), *defines, "-S", str(psrc), "-o", str(asm))
    if p.returncode == 0:
        asm.write_text(gcc_stack.fix_asm(asm.read_text("utf-8", errors="ignore"))[0], "utf-8")
        p = gcc(*flags(), "-c", str(asm), "-o", str(obj))
    if p.returncode != 0:
        if obj.exists():
            obj.unlink()
        return False, p.stdout + p.stderr
    return True, p.stdout + p.stderr


def assemble(s: Path, o: Path) -> tuple[bool, str]:
    p = gcc(*flags(), "-c", str(s), "-o", str(o))
    return p.returncode == 0, p.stdout + p.stderr


def link(objs: list[str], exe: Path, ld_script: Path, extra: list[str] | tuple = ()) -> tuple[bool, str]:
    """objs may contain an @response-file. Links libgcc (64-bit helpers) and the game's memcpy."""
    p = gcc(*flags(), "-nostdlib", "-static", *objs, "-o", str(exe), f"-Wl,-T,{ld_script}", "-Wl,--no-gc-sections",
            "-Wl,--no-warn-mismatch", f"-Wl,--defsym=memcpy={_cfg()['memcpy']}", *extra, "-lgcc")
    return p.returncode == 0, p.stdout + p.stderr


def ld_text(base: int, entry: str | None = None) -> str:
    return ((f"ENTRY({entry})\n" if entry else "") +
            f"SECTIONS {{\n . = 0x{base:X};\n .text : {{ *(.text .text.*) }}\n . = ALIGN(16);\n"
            " .rodata : { *(.rodata .rodata.*) }\n . = ALIGN(16);\n .data : { *(.data .data.* .sdata .sdata.*) }\n"
            " . = ALIGN(16);\n .bss : { *(.bss .bss.* .sbss .sbss.* COMMON) }\n " + DISCARD + "\n}\n")


def abs_symbols(obj: Path) -> list[tuple[str, int]]:
    """Undefined func_/D_ symbols of obj with their real addresses ($gp-relative D_ offsets resolved)."""
    out = []
    with open(obj, "rb") as f:
        for s in ELFFile(f).get_section_by_name(".symtab").iter_symbols():
            m = SYM_RE.match(s.name)
            if m and s["st_shndx"] == "SHN_UNDEF":
                val = int(m.group(1), 16)
                if s.name.startswith("D_") and (val <= 0xFFFF or val >= 0xFFFF8000):
                    v16 = val & 0xFFFF
                    val = GP_BASE + (v16 - 0x10000 if v16 >= 0x8000 else v16)
                out.append((s.name, val))
    return out


def abs_stub(syms: list[tuple[str, int]]) -> str:
    return "".join(f".globl {n}\n.set {n}, 0x{a:08x}\n" for n, a in syms) + "\n"


def build(src: Path, func_name: str, func_addr: int, opt: str, outdir: Path, tag_extra: str = "",
          defines: list[str] | tuple = ()) -> BuildResult:
    """Compile src and link it at func_addr. Returns the function's bytes and all loaded segments."""
    outdir.mkdir(parents=True, exist_ok=True)
    opt = norm_opt(opt)
    tag = opt.lstrip("-") + tag_extra
    obj, exe = outdir / f"cand_{tag}.o", outdir / f"cand_{tag}.elf"
    ok, log = compile_c(src, obj, opt, [f"-DPS2_SELF_{func_addr:08X}", *defines])
    if not ok:
        return BuildResult(False, log=log, opt=opt)
    link_objs = [str(obj)]
    syms = abs_symbols(obj)
    if syms:
        stub_s, stub_o = outdir / f"abs_{tag}.s", outdir / f"abs_{tag}.o"
        stub_s.write_text(abs_stub(syms), "ascii")
        ok, log = assemble(stub_s, stub_o)
        if not ok:
            return BuildResult(False, log=log, opt=opt)
        link_objs.insert(0, str(stub_o))
    ld = outdir / f"link_{tag}.ld"
    ld.write_text(ld_text(func_addr, func_name), "ascii")
    ok, log = link(link_objs, exe, ld)
    if not ok:
        return BuildResult(False, log=log, opt=opt)

    with open(exe, "rb") as f:
        elf = ELFFile(f)
        for sym in elf.get_section_by_name(".symtab").iter_symbols():
            if sym.name == func_name and sym["st_size"] > 0:
                addr, size = sym["st_value"] & ~1, sym["st_size"]
                segs = [(s.header.p_vaddr, s.data().ljust(s.header.p_memsz, b"\0")) for s in elf.iter_segments()
                        if s.header.p_type == "PT_LOAD"]
                for seg in elf.iter_segments():
                    h = seg.header
                    if h.p_type == "PT_LOAD" and h.p_vaddr <= addr < h.p_vaddr + h.p_filesz:
                        data = seg.data()[addr - h.p_vaddr: addr - h.p_vaddr + size]
                        return BuildResult(True, data, log, opt, addr, segs)
    return BuildResult(False, log=f"{log}\nsymbol {func_name} not found/zero-size in linked ELF", opt=opt)
