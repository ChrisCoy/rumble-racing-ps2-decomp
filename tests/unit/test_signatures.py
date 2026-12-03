"""Unit & relocation tests for ps2tr.signatures and sigmatch.py."""
from __future__ import annotations

import struct
import tempfile
import unittest
from pathlib import Path

from ps2tr import load_config, names, signatures
from tools import sigmatch


def _pack_insns(*words: int) -> bytes:
    return b"".join(struct.pack("<I", w) for w in words)


class TestMipsMasking(unittest.TestCase):
    """Verify MIPS R5900 instruction masking invariants."""

    def test_jal_and_j_wildcard_26bit_target(self):
        # jal 0x00101234  vs  jal 0x00189ABC ; nop ; jr $ra ; nop
        a = _pack_insns(0x0C04048D, 0x00000000, 0x03E00008, 0x00000000)
        b = _pack_insns(0x0C0626AF, 0x00000000, 0x03E00008, 0x00000000)
        ma = signatures.mask_function(a, 0x00100000)
        mb = signatures.mask_function(b, 0x00150000)
        self.assertEqual(ma.masks[0], 0xFC000000)
        self.assertEqual(ma.sig_hash, mb.sig_hash)
        self.assertEqual(ma.callees, [(0, 0x00101234)])
        self.assertEqual(mb.callees, [(0, 0x00189ABC)])

    def test_gp_relative_wildcarded(self):
        # lw $v0, -0x7C40($gp)  vs  lw $v0, -0x7B00($gp) ; jr $ra ; nop
        a = _pack_insns(0x8F8283C0, 0x03E00008, 0x00000000)
        b = _pack_insns(0x8F828500, 0x03E00008, 0x00000000)
        ma = signatures.mask_function(a, 0x00100000)
        mb = signatures.mask_function(b, 0x00120000)
        self.assertEqual(ma.masks[0], 0xFFFF0000)
        self.assertEqual(ma.sig_hash, mb.sig_hash)
        self.assertEqual(ma.data_refs, [(0, "gp", -0x7C40)])
        self.assertEqual(mb.data_refs, [(0, "gp", -0x7B00)])

    def test_lui_lo16_ram_pointer_wildcarded_but_mmio_and_float_exact(self):
        # RAM pointer: lui $v0, 0x001F ; lw $v0, -0x6550($v0) -> 0x001E9AB0
        # vs           lui $v0, 0x0022 ; lw $v0, 0x1234($v0)  -> 0x00221234
        a = _pack_insns(0x3C02001F, 0x8C429AB0, 0x03E00008, 0x00000000)
        b = _pack_insns(0x3C020022, 0x8C421234, 0x03E00008, 0x00000000)
        ma = signatures.mask_function(a, 0x00100000)
        mb = signatures.mask_function(b, 0x00140000)
        self.assertEqual(ma.masks[0], 0xFFFF0000)
        self.assertEqual(ma.masks[1], 0xFFFF0000)
        self.assertEqual(ma.sig_hash, mb.sig_hash)
        self.assertEqual(ma.data_refs, [(1, "abs", 0x001E9AB0)])

        # Hardware MMIO (GS 0x12001000): lui $v0, 0x1200 ; sd $a0, 0x1000($v0) -> MUST STAY EXACT
        mmio = _pack_insns(0x3C021200, 0xFC441000, 0x03E00008, 0x00000000)
        mm = signatures.mask_function(mmio, 0x00100000)
        self.assertEqual(mm.masks, [0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF])

        # Float constant 1.0f (0x3F800000): lui $v0, 0x3F80 ; mtc1 $v0, $f0 -> MUST STAY EXACT
        flt = _pack_insns(0x3C023F80, 0x44820000, 0x03E00008, 0x00000000)
        mf = signatures.mask_function(flt, 0x00100000)
        self.assertEqual(mf.masks, [0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF])

    def test_indexed_global_array_lui_addu_lw(self):
        # lui $v1, 0x001F ; addu $v1, $v1, $a0 ; lw $v0, 0x01A0($v1)
        a = _pack_insns(0x3C03001F, 0x00641821, 0x8C6201A0, 0x03E00008, 0x00000000)
        b = _pack_insns(0x3C030025, 0x00641821, 0x8C620400, 0x03E00008, 0x00000000)
        ma = signatures.mask_function(a, 0x00100000)
        mb = signatures.mask_function(b, 0x00130000)
        self.assertEqual(ma.masks[0], 0xFFFF0000)
        self.assertEqual(ma.masks[2], 0xFFFF0000)
        self.assertEqual(ma.sig_hash, mb.sig_hash)

    def test_decode_db_words_roundtrip(self):
        code = _pack_insns(0x0C04048D, 0x8F8283C0, 0x03E00008, 0x00000000)
        mf = signatures.mask_function(code, 0x00100000)
        w, m = signatures.decode_db_words(mf.words_hex(), mf.sparse_masks())
        self.assertEqual(w, mf.words)
        self.assertEqual(m, mf.masks)


class TestRelocationAndExporters(unittest.TestCase):
    """End-to-end relocation matching and export verification on SLUS_201.74."""

    def test_relocated_and_perturbed_elf_matching(self):
        cfg = load_config()
        src_elf = Path(cfg["inputs"]["elf"])
        if not src_elf.exists():
            self.skipTest("Reference ELF not present")

        db_path = sigmatch.DEFAULT_DB
        db = signatures.load_signature_db(db_path) if db_path.exists() else signatures.build_signature_db()

        with tempfile.TemporaryDirectory(prefix="ps2tr_test_sig_") as td:
            td_p = Path(td)
            rel_elf = td_p / "relocated.elf"
            rel_csv = td_p / "relocated.csv"
            shift, _ = sigmatch._make_relocated_elf(
                src_elf, rel_elf, code_shift=0x4000, gp_shift=0x120, data_shift=0x3000, mutate_count=20
            )
            fmap_rows = names.read_rows(names.FUNCTION_MAP)
            lines = ["Name,Start,End,Size"]
            expected = {}
            for r in fmap_rows:
                old_a = int(r["address"], 16)
                sz = int(r["size"])
                new_a = old_a + shift
                lines.append(f"FUN_{new_a:08X},0x{new_a:08X},0x{new_a + sz:08X},{sz}")
                expected[(r.get("readable") or r["original"]).strip()] = new_a
            rel_csv.write_text("\n".join(lines) + "\n", encoding="utf-8")

            res = signatures.match_database_to_elf(
                db, rel_elf, target_functions_csv=rel_csv, target_gp=0x1F16F0 + 0x3000 - 0x120
            )
            correct = sum(1 for m in res.matches if expected.get(m.src_name) == m.dst_address)
            precision = correct / max(1, len(res.matches))
            recall = correct / max(1, len(expected))
            self.assertGreaterEqual(precision, 0.995, f"precision too low: {precision:.4f}")
            self.assertGreaterEqual(recall, 0.98, f"recall too low: {recall:.4f}")
            self.assertGreaterEqual(res.stats["data_symbols_matched"], 25)

            # Verify all exporters produce valid non-empty files
            out_dir = td_p / "exports"
            signatures.export_function_map_csv(res, out_dir / "function_map.csv")
            signatures.export_data_map_csv(res, out_dir / "data_map.csv")
            signatures.export_ps2recomp_toml(res, out_dir / "ps2recomp_stubs.toml")
            signatures.export_ghidra_csv(res, out_dir / "ghidra_symbols.csv")
            signatures.export_match_report(res, out_dir / "match_report.json")
            for fn in ("function_map.csv", "data_map.csv", "ps2recomp_stubs.toml", "ghidra_symbols.csv", "match_report.json"):
                self.assertTrue((out_dir / fn).stat().st_size > 100, f"{fn} unexpectedly small")

            # Verify ELF-only auto-discovery + --sdk-only mode
            res_sdk = signatures.match_database_to_elf(db, rel_elf, sdk_only=True)
            self.assertGreaterEqual(res_sdk.stats["matched"], 350)


if __name__ == "__main__":
    unittest.main()
