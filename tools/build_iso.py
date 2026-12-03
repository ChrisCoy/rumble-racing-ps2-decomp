#!/usr/bin/env python
"""Build a standalone bootable PS2 ISO image (`work/RumbleRacing_recomp.iso`) from the compiled C ELF.

How it works:
  1. Runs `build_full_elf.py` (unless `--no-build`) to produce `work/SLUS_201.74.full`.
  2. Extracts every 2048-byte user-data sector from the original retail Mode2/Form1 CD image
     (`Rumble Racing (USA).bin`), keeping every original file (DATA/*, MODULES/*, GLBLDATA.PS2,
     SYSTEM.CNF) at its exact original LBA and preserving the PS2 boot sectors.
  3. Appends the freshly compiled `SLUS_201.74.full` at the end of the image (+ 150 lead-out sectors).
  4. Patches ONLY the ISO-9660 Primary Volume Descriptor (volume_space_size) and the root directory
     entry for `SLUS_201.74;1` (extent LBA + file length, both LE and BE).
  5. Verifies the generated ISO by reading `SLUS_201.74;1` back through the ISO-9660 structures and
     checking its SHA-256 against the built ELF.

Usage:
    .venv\\Scripts\\python build_iso.py
    .venv\\Scripts\\python build_iso.py --no-build --elf work/SLUS_201.74.full --output work/RumbleRacing_recomp.iso
"""
from __future__ import annotations

import argparse
import hashlib
import struct
import subprocess
import sys
from pathlib import Path

_REPO_ROOT = Path(__file__).resolve().parent.parent
if str(_REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT))

from ps2tr import ROOT, load_config

SECTOR_RAW = 2352
SECTOR_USER = 2048
MODE2_DATA_OFF = 24
LEADOUT_SECTORS = 150


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def patch_both_endian_u32(buf: bytearray, offset: int, value: int) -> None:
    struct.pack_into("<I", buf, offset, value)
    struct.pack_into(">I", buf, offset + 4, value)


def find_dir_entry(dir_data: bytes, target_name: str) -> int:
    pos = 0
    while pos < len(dir_data):
        rlen = dir_data[pos]
        if rlen == 0:
            pos = ((pos // SECTOR_USER) + 1) * SECTOR_USER
            continue
        nlen = dir_data[pos + 32]
        name = dir_data[pos + 33 : pos + 33 + nlen].decode("ascii", "replace")
        if name.upper() == target_name.upper():
            return pos
        pos += rlen
    raise RuntimeError(f"ISO-9660 root directory entry {target_name!r} not found")


def build_iso(orig_bin: Path, elf_path: Path, out_iso: Path) -> None:
    if not orig_bin.exists():
        raise FileNotFoundError(f"Original disc image not found: {orig_bin}")
    if not elf_path.exists():
        raise FileNotFoundError(f"Compiled ELF not found: {elf_path}")

    bin_size = orig_bin.stat().st_size
    if bin_size % SECTOR_RAW != 0:
        raise RuntimeError(f"Unexpected BIN size {bin_size} (not a multiple of {SECTOR_RAW})")
    orig_sectors = bin_size // SECTOR_RAW

    elf_bytes = elf_path.read_bytes()
    elf_sha = sha256_bytes(elf_bytes)
    elf_sectors = (len(elf_bytes) + SECTOR_USER - 1) // SECTOR_USER
    elf_padded = elf_bytes.ljust(elf_sectors * SECTOR_USER, b"\x00")

    new_elf_lba = orig_sectors
    new_total_sectors = orig_sectors + elf_sectors + LEADOUT_SECTORS

    out_iso.parent.mkdir(parents=True, exist_ok=True)
    tmp_iso = out_iso.with_suffix(out_iso.suffix + ".tmp")

    print(f"Converting {orig_bin.name} ({orig_sectors} Mode2/2352 sectors) -> {out_iso.name} ...")
    chunk_sectors = 4096  # ~9.6 MB raw / 8 MB user data per chunk
    with orig_bin.open("rb") as fin, tmp_iso.open("wb") as fout:
        remaining = orig_sectors
        while remaining > 0:
            take = min(chunk_sectors, remaining)
            raw = fin.read(take * SECTOR_RAW)
            mv = memoryview(raw)
            out_buf = bytearray(take * SECTOR_USER)
            for i in range(take):
                s_off = i * SECTOR_RAW + MODE2_DATA_OFF
                d_off = i * SECTOR_USER
                out_buf[d_off : d_off + SECTOR_USER] = mv[s_off : s_off + SECTOR_USER]
            fout.write(out_buf)
            remaining -= take

        # Append compiled ELF + lead-out padding
        fout.write(elf_padded)
        fout.write(b"\x00" * (LEADOUT_SECTORS * SECTOR_USER))

    # Patch PVD (LBA 16) and root directory entry for SLUS_201.74;1
    with tmp_iso.open("r+b") as f:
        f.seek(16 * SECTOR_USER)
        pvd = bytearray(f.read(SECTOR_USER))
        if pvd[0:6] != b"\x01CD001":
            raise RuntimeError(f"Invalid PVD signature at LBA 16: {bytes(pvd[0:6])!r}")

        patch_both_endian_u32(pvd, 80, new_total_sectors)
        root_lba = struct.unpack_from("<I", pvd, 156 + 2)[0]
        root_len = struct.unpack_from("<I", pvd, 156 + 10)[0]

        f.seek(16 * SECTOR_USER)
        f.write(pvd)

        root_secs = (root_len + SECTOR_USER - 1) // SECTOR_USER
        f.seek(root_lba * SECTOR_USER)
        root_dir = bytearray(f.read(root_secs * SECTOR_USER))

        entry_off = find_dir_entry(root_dir, "SLUS_201.74;1")
        old_lba = struct.unpack_from("<I", root_dir, entry_off + 2)[0]
        old_len = struct.unpack_from("<I", root_dir, entry_off + 10)[0]
        patch_both_endian_u32(root_dir, entry_off + 2, new_elf_lba)
        patch_both_endian_u32(root_dir, entry_off + 10, len(elf_bytes))

        f.seek(root_lba * SECTOR_USER)
        f.write(root_dir)

    tmp_iso.replace(out_iso)

    # Verify the written ISO by re-parsing PVD -> root dir -> SLUS_201.74;1
    with out_iso.open("rb") as f:
        f.seek(16 * SECTOR_USER)
        pvd_chk = f.read(SECTOR_USER)
        vol_le = struct.unpack_from("<I", pvd_chk, 80)[0]
        vol_be = struct.unpack_from(">I", pvd_chk, 84)[0]
        assert vol_le == vol_be == new_total_sectors, "PVD volume_space_size verification failed"

        rlba = struct.unpack_from("<I", pvd_chk, 156 + 2)[0]
        rlen = struct.unpack_from("<I", pvd_chk, 156 + 10)[0]
        f.seek(rlba * SECTOR_USER)
        rdir = f.read(((rlen + SECTOR_USER - 1) // SECTOR_USER) * SECTOR_USER)
        eoff = find_dir_entry(rdir, "SLUS_201.74;1")
        elba = struct.unpack_from("<I", rdir, eoff + 2)[0]
        elen = struct.unpack_from("<I", rdir, eoff + 10)[0]
        assert elba == new_elf_lba and elen == len(elf_bytes), "SLUS_201.74;1 directory entry verification failed"

        f.seek(elba * SECTOR_USER)
        got_elf = f.read(elen)
        got_sha = sha256_bytes(got_elf)
        assert got_sha == elf_sha, f"Embedded ELF SHA-256 mismatch: {got_sha} != {elf_sha}"

    print(f"Patched SLUS_201.74;1: LBA {old_lba} ({old_len} B) -> LBA {new_elf_lba} ({len(elf_bytes)} B)")
    print(f"Verified embedded ELF SHA-256: {elf_sha}")
    print(f"Bootable ISO written to: {out_iso} ({out_iso.stat().st_size / (1024 * 1024):.1f} MB, {new_total_sectors} sectors)")


def main() -> int:
    cfg = load_config()
    default_bin = Path(cfg["pcsx2"]["disc"])
    ap = argparse.ArgumentParser(description="Build a standalone bootable PS2 ISO from the compiled C ELF.")
    ap.add_argument("--no-build", action="store_true", help="skip running build_full_elf.py and reuse existing ELF")
    ap.add_argument("--elf", default=str(ROOT / "work" / "SLUS_201.74.full"), help="compiled ELF to inject")
    ap.add_argument("--orig-bin", default=str(default_bin), help="original retail Rumble Racing .bin image")
    ap.add_argument("--output", default=str(ROOT / "work" / "RumbleRacing_recomp.iso"), help="output .iso path")
    args = ap.parse_args()

    if not args.no_build:
        print("Building ELF from organized src/ ...")
        r = subprocess.run([sys.executable, str(ROOT / "tools" / "build_full_elf.py")], cwd=ROOT)
        if r.returncode != 0:
            return r.returncode

    build_iso(Path(args.orig_bin), Path(args.elf), Path(args.output))
    return 0


if __name__ == "__main__":
    sys.exit(main())
