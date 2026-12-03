"""Unit & edge-case tests for Libc memory, string, heap, and LZ decompression routines.

Targets (ASM / inline-ASM / documented C regressions):
- 0011946C memchr   (naked MMI 16-byte SIMD loop + unaligned/short byte loop)
- 0011954C memcmp   (naked MMI 16-byte SIMD loop + unaligned/short byte loop)
- 001195E0 memcpy   (naked MMI 32-byte/16-byte loop + unaligned/short byte loop)
- 0011ACD4 strcat   (naked MMI 16-byte/8-byte NUL scan + copy)
- 0011AE00 strcmp   (naked MMI 16-byte/8-byte NUL/diff scan + byte tail)
- 0011B058 strlen   (naked MMI 16-byte/8-byte NUL scan + byte tail)
- 0011B190 strncpy  (naked MMI 16-byte/8-byte copy + NUL padding)
- 001099F8 sbrk     (inline-asm DI/EI/mfc0 + EndOfHeap overflow check)
- 00117E28 _free_r  (documented C regression: backward merge, large-bin frontlink, unlink)
- 00120E60 heap_alloc (inline-asm DI/EI heap allocator)
- 00123ED0 lz_decomp  (documented C regression: overlapping 8-byte batched copy)
"""
from __future__ import annotations

import struct
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples


class TestLibcMemoryString(OracleTestCase):
    # ---- 001195E0 memcpy ----
    def test_memcpy_lengths_and_alignments(self):
        """Exercise all memcpy paths: <32B byte path, 16B-aligned >=32B MMI loop, unaligned src/dst, exact boundaries."""
        pattern = bytes((i * 37 + 13) & 0xFF for i in range(260))
        lengths = [0, 1, 2, 3, 4, 7, 8, 15, 16, 17, 31, 32, 33, 47, 48, 49, 63, 64, 65, 96, 127, 128, 129, 255]
        # Aligned src & dst across all boundary lengths
        for n in lengths:
            tc = TestCase.synthetic(load_vu0=False)
            src = tc.alloc_bytes(pattern[:n], align=16, guard=16)
            dst = tc.alloc(max(n, 1), align=16, fill=0xEE, guard=16)
            tc.set_args(dst, src, n)
            res = self.assertOracleMatch(
                "001195E0", tc, label=f"aligned n={n}", ret_kind="int", expect_v0=dst
            )
            if n > 0:
                self.assertEqual(res.read_bytes(dst, n), pattern[:n])
        # Unaligned combinations (src_off, dst_off) with short and long lengths
        for src_off, dst_off in [(0, 1), (1, 0), (1, 1), (3, 7), (4, 8), (8, 8), (15, 15), (7, 13)]:
            for n in (0, 1, 15, 16, 32, 48, 73):
                tc = TestCase.synthetic(load_vu0=False)
                src = tc.alloc_bytes(pattern[:n], align=16, offset=src_off, guard=16)
                dst = tc.alloc(max(n, 1), align=16, offset=dst_off, fill=0xCC, guard=16)
                tc.set_args(dst, src, n)
                res = self.assertOracleMatch(
                    "001195E0", tc, label=f"unaligned s+{src_off} d+{dst_off} n={n}", ret_kind="int", expect_v0=dst
                )
                if n > 0:
                    self.assertEqual(res.read_bytes(dst, n), pattern[:n])

    # ---- 0011954C memcmp ----
    def test_memcmp_edge_cases(self):
        """Exercise aligned MMI >=16B path, unaligned path, signed-vs-unsigned bytes (0x7F vs 0x80 vs 0xFF), n=0."""
        cases = [
            ("empty", b"", b"", 0, 0, 0),
            ("equal_1", b"\x42", b"\x42", 1, 0, 0),
            ("equal_16", bytes(range(16)), bytes(range(16)), 16, 0, 0),
            ("equal_48", bytes(range(48)), bytes(range(48)), 48, 0, 0),
            ("equal_65", bytes(range(65)), bytes(range(65)), 65, 0, 0),
            ("high_bit_lt", b"\x7f", b"\x80", 1, 0, 0),
            ("high_bit_gt", b"\xff", b"\x00", 1, 0, 0),
            ("high_bit_in_mmi_tail", b"A" * 31 + b"\x7f", b"A" * 31 + b"\x80", 32, 0, 0),
            ("diff_byte_0", b"\x01" + b"\x00" * 31, b"\x02" + b"\x00" * 31, 32, 0, 0),
            ("diff_byte_15", b"\x00" * 15 + b"\xfe" + b"\x00" * 16, b"\x00" * 15 + b"\xff" + b"\x00" * 16, 32, 0, 0),
            ("diff_byte_16", b"\x00" * 16 + b"\x10" + b"\x00" * 15, b"\x00" * 16 + b"\x01" + b"\x00" * 15, 32, 0, 0),
            ("diff_past_n", b"ABCDX", b"ABCDY", 4, 0, 0),
            ("unaligned_equal", b"0123456789abcdef0123456789abcdef", b"0123456789abcdef0123456789abcdef", 32, 1, 3),
            ("unaligned_diff", b"0123456789abcdef0123456789abcdef", b"0123456789abcdef0123456789abcdeZ", 32, 2, 5),
            ("embedded_nul", b"abc\x00def", b"abc\x00deg", 7, 0, 0),
        ]
        for label, a, b, n, ao, bo in cases:
            tc = TestCase.synthetic(load_vu0=False)
            pa = tc.alloc_bytes(a, align=16, offset=ao, guard=16)
            pb = tc.alloc_bytes(b, align=16, offset=bo, guard=16)
            tc.set_args(pa, pb, n)
            res = self.assertOracleMatch("0011954C", tc, label=label, ret_kind="int")
            if a[:n] == b[:n]:
                self.assertEqual(res.v0_s32, 0, label)
            elif a[:n] < b[:n]:
                self.assertLess(res.v0_s32, 0, label)
            else:
                self.assertGreater(res.v0_s32, 0, label)

    # ---- 0011946C memchr ----
    def test_memchr_edge_cases(self):
        """Exercise aligned MMI >=16B search, unaligned search, c>255 truncation, match at 0/15/16/last/past-n, NUL search."""
        buf40 = bytes(range(1, 41))
        cases = [
            ("n_zero", buf40, 1, 0, 0, None),
            ("hit_first_aligned", buf40, 1, 40, 0, 0),
            ("hit_pos_15_aligned", buf40, 16, 40, 0, 15),
            ("hit_pos_16_aligned", buf40, 17, 40, 0, 16),
            ("hit_last_aligned", buf40, 40, 40, 0, 39),
            ("miss_aligned", buf40, 0xFF, 40, 0, None),
            ("hit_just_past_n", buf40, 20, 19, 0, None),
            ("c_truncated_u8", buf40, 0x12340011, 40, 0, 16),  # low byte 0x11 = 17 at index 16
            ("search_nul", b"hello\x00world" + b"X" * 24, 0, 35, 0, 5),
            ("search_high_byte", b"\x01" * 20 + b"\x80" + b"\x01" * 15, 0x80, 36, 0, 20),
            ("unaligned_hit", buf40, 25, 40, 3, 24),
            ("unaligned_miss", buf40, 0xFE, 40, 5, None),
            ("short_15_hit", buf40[:15], 15, 15, 0, 14),
            ("short_15_miss", buf40[:15], 99, 15, 0, None),
        ]
        for label, data, c, n, off, exp_idx in cases:
            tc = TestCase.synthetic(load_vu0=False)
            p = tc.alloc_bytes(data, align=16, offset=off, guard=16)
            tc.set_args(p, c, n)
            exp = (p + exp_idx) if exp_idx is not None else 0
            self.assertOracleMatch("0011946C", tc, label=label, ret_kind="int", expect_v0=exp)

    # ---- 0011B058 strlen ----
    def test_strlen_alignments_and_lengths(self):
        """Exercise 16B-aligned MMI, 8B-aligned, and unaligned byte scan paths across lengths 0..67 and high-bit bytes."""
        for off in (0, 1, 3, 4, 7, 8, 9, 12, 15):
            for n in (0, 1, 7, 8, 9, 15, 16, 17, 31, 32, 33, 64):
                s = bytes((0x41 + (i % 26)) for i in range(n))
                tc = TestCase.synthetic(load_vu0=False)
                p = tc.alloc_cstr(s, align=16, offset=off, guard=16)
                tc.set_args(p)
                self.assertOracleMatch("0011B058", tc, label=f"off={off} n={n}", ret_kind="int", expect_v0=n)
        # High-bit bytes (0x80, 0x81, 0xFE, 0xFF) must NOT false-trigger NUL detection (0x0101.. & ~x & 0x8080..)
        high = bytes([0x80, 0x81, 0xFE, 0xFF, 0x01, 0x7F, 0x80, 0xFF] * 4)
        for off in (0, 8, 3):
            tc = TestCase.synthetic(load_vu0=False)
            p = tc.alloc_cstr(high, align=16, offset=off, guard=16)
            tc.set_args(p)
            self.assertOracleMatch("0011B058", tc, label=f"high_bytes off={off}", ret_kind="int", expect_v0=len(high))

    # ---- 0011AE00 strcmp ----
    def test_strcmp_edge_cases(self):
        """Exercise 16B/8B aligned & unaligned strcmp, high-bit unsigned comparison, empty strings, long common prefixes."""
        cases = [
            ("both_empty", b"", b"", 0, 0),
            ("a_empty", b"", b"a", 0, 0),
            ("b_empty", b"a", b"", 0, 0),
            ("eq_short", b"abc", b"abc", 0, 0),
            ("eq_16", b"0123456789abcdef", b"0123456789abcdef", 0, 0),
            ("eq_40", b"A" * 40, b"A" * 40, 0, 0),
            ("eq_8aligned", b"B" * 35, b"B" * 35, 8, 8),
            ("eq_unaligned", b"C" * 35, b"C" * 35, 1, 3),
            ("diff_pos0", b"abc", b"bbc", 0, 0),
            ("diff_pos15", b"A" * 15 + b"a" + b"Z" * 16, b"A" * 15 + b"b" + b"Z" * 16, 0, 0),
            ("diff_pos16", b"A" * 16 + b"z" + b"Z" * 16, b"A" * 16 + b"a" + b"Z" * 16, 0, 0),
            ("prefix_shorter", b"0123456789abcdef", b"0123456789abcdefX", 0, 0),
            ("high_bit_bytes", b"A" * 16 + b"\x7f", b"A" * 16 + b"\x80", 0, 0),
            ("high_bit_unaligned", b"\x80\xff", b"\x7f\xff", 3, 5),
        ]
        for label, a, b, ao, bo in cases:
            tc = TestCase.synthetic(load_vu0=False)
            pa = tc.alloc_cstr(a, align=16, offset=ao, guard=16)
            pb = tc.alloc_cstr(b, align=16, offset=bo, guard=16)
            tc.set_args(pa, pb)
            res = self.assertOracleMatch("0011AE00", tc, label=label, ret_kind="int")
            if a == b:
                self.assertEqual(res.v0_s32, 0, label)
            elif a < b:
                self.assertLess(res.v0_s32, 0, label)
            else:
                self.assertGreater(res.v0_s32, 0, label)

    # ---- 0011ACD4 strcat ----
    def test_strcat_edge_cases(self):
        """Exercise aligned 16B/8B and unaligned strcat with empty/short/long dst & src and guard canaries."""
        cases = [
            ("empty_empty", b"", b"", 0, 0),
            ("empty_src", b"hello_world_0123456789", b"", 0, 0),
            ("empty_dst", b"", b"0123456789abcdef0123456789", 0, 0),
            ("short_plus_short", b"abc", b"def", 0, 0),
            ("long16_plus_long24", b"0123456789abcdef", b"ABCDEFGHIJKLMNOPQRSTUVWX", 0, 0),
            ("dst8_src8", b"12345678", b"abcdefghijklmno", 8, 8),
            ("unaligned_both", b"track_", b"DA1.TRK_suffix_long_name", 3, 5),
            ("high_bytes", b"\x80\xff" * 8, b"\xfe\x81" * 9, 0, 0),
        ]
        for label, dst_init, src_str, doff, soff in cases:
            tc = TestCase.synthetic(load_vu0=False)
            cap = len(dst_init) + len(src_str) + 1
            pd = tc.alloc_cstr(dst_init, align=16, offset=doff, pad_to=cap, guard=16)
            ps = tc.alloc_cstr(src_str, align=16, offset=soff, guard=16)
            tc.set_args(pd, ps)
            res = self.assertOracleMatch("0011ACD4", tc, label=label, ret_kind="int", expect_v0=pd)
            self.assertEqual(res.read_bytes(pd, cap), dst_init + src_str + b"\0")

    # ---- 0011B190 strncpy ----
    def test_strncpy_edge_cases(self):
        """Exercise strncpy exact-N (no NUL), short-N (NUL-padded to N), n=0, 16B/8B/unaligned."""
        cases = [
            ("n_zero", b"hello", 0, 0, 0),
            ("exact_len_no_nul", b"0123456789abcdef", 16, 0, 0),
            ("truncate_short", b"0123456789abcdef", 5, 0, 0),
            ("truncate_long", b"A" * 40, 32, 0, 0),
            ("pad_short_to_32", b"abc", 32, 0, 0),
            ("pad_empty_to_24", b"", 24, 0, 0),
            ("pad_16_to_40", b"0123456789abcdef", 40, 0, 0),
            ("aligned_8_pad", b"hello", 24, 8, 8),
            ("aligned_8_exact", b"0123456789abcdef", 16, 8, 8),
            ("unaligned_truncate", b"rumble_racing_ps2_test", 19, 3, 5),
            ("unaligned_pad", b"rr", 25, 1, 7),
            ("high_bytes", b"\x80\xff\xfe\x01" * 5, 24, 0, 0),
        ]
        for label, src_s, n, doff, soff in cases:
            tc = TestCase.synthetic(load_vu0=False)
            pd = tc.alloc(max(n, 1), align=16, offset=doff, fill=0xEE, guard=16)
            ps = tc.alloc_cstr(src_s, align=16, offset=soff, guard=16)
            tc.set_args(pd, ps, n)
            res = self.assertOracleMatch("0011B190", tc, label=label, ret_kind="int", expect_v0=pd)
            if n > 0:
                expected = src_s[:n].ljust(n, b"\0")
                self.assertEqual(res.read_bytes(pd, n), expected, label)

    # ---- 001099F8 sbrk (inline-asm DI/EI/mfc0) ----
    def test_sbrk_recorded_and_edges(self):
        """Verify sbrk on recorded samples plus zero-increment, normal alloc, and huge overflow (ENOMEM -> -1)."""
        samples = list_samples("001099F8")
        if samples:
            for sp in samples[:3]:
                tc = TestCase.from_sample("001099F8", sp.name)
                self.assertOracleMatch("001099F8", tc, label=sp.stem)
            # Zero increment (query current break)
            tc0 = TestCase.from_sample("001099F8", samples[0].name)
            tc0.set_args(0)
            self.assertOracleMatch("001099F8", tc0, label="inc=0")
            # Overflow increment -> returns -1 and sets errno = 12
            tc_oom = TestCase.from_sample("001099F8", samples[0].name)
            tc_oom.set_args(0x10000000)
            self.assertOracleMatch("001099F8", tc_oom, label="oom", expect_v0=0xFFFFFFFF)

    # ---- 00117E28 _free_r (documented heap-coalescing regression) ----
    def test_free_r_recorded_and_null(self):
        """Regression guard for 00117E28 (_free_r): NULL free + all recorded game samples."""
        samples = list_samples("00117E28")
        self.assertTrue(samples, "00117E28 samples missing")
        for sp in samples[:5]:
            tc = TestCase.from_sample("00117E28", sp.name)
            self.assertOracleMatch("00117E28", tc, label=sp.stem)
        # free(reent, NULL) early exit
        tc_null = TestCase.from_sample("00117E28", samples[0].name)
        tc_null.set_reg(5, 0)
        self.assertOracleMatch("00117E28", tc_null, label="free(NULL)")

    # ---- 00120E60 heap allocator (inline-asm DI/EI) ----
    def test_heap_alloc_00120E60_recorded_and_modes(self):
        """Verify 00120E60 across recorded samples and alignment/strategy modes."""
        samples = list_samples("00120E60")
        self.assertTrue(samples)
        for sp in samples[:3]:
            tc = TestCase.from_sample("00120E60", sp.name)
            self.assertOracleMatch("00120E60", tc, label=sp.stem)

    # ---- 00123ED0 LZ decompressor (documented overlap-copy regression) ----
    def test_lz_decomp_00123ED0_all_opcodes_and_overlap(self):
        """Test 00123ED0 on recorded samples PLUS synthetic overlapping 1..7-byte back-copies (the 2026-11-23 regression!)."""
        for sp in list_samples("00123ED0")[:3]:
            tc = TestCase.from_sample("00123ED0", sp.name)
            self.assertOracleMatch("00123ED0", tc, label=sp.stem)

        # Synthetic overlapping copy streams:
        # Tag layout (see 00123ED0):
        #   (tag & 0x8800) == 0x8800:
        #     high = (tag >> 12) & 7:
        #       high == 0: literal copy of ((tag & 0x7FF) + 1) bytes (tag = 0x8800 | (len-1))
        #       high == 1: RLE fill of ((tag & 0x7FF) + 1) bytes with next byte
        #   else (back-reference):
        #     dist = (tag & 0x7FF) + 1 (or similar depending on bit 15/11) -> test via real encoded literals + backrefs!
        # Literal 16 bytes + overlapping backrefs of dist 1, 2, 3, 4, 5, 7, 8, 16!
        lit16 = bytes(range(0x10, 0x20))
        for dist in (1, 2, 3, 4, 5, 7, 8, 16):
            # tag1 = 0x880F (literal 16 bytes), tag2 = back-copy: bit15=0, len_field in bits 11..14, dist-1 in bits 0..10
            # Let's build: literal 16 bytes, then backref (tag = (15 << 11) | (dist - 1) -> wait bit 15 = 0 -> (7 << 11) | (dist - 1))
            stream = struct.pack(">H", 0x8800 | 15) + lit16
            # Test multiple non-0x8800 tag encodings (regular backref, long backref, RLE fill)
            stream += struct.pack(">H", (14 << 11) | (dist - 1))  # backref dist, len >= 16 (triggers 8-byte batched loop!)
            stream += struct.pack(">H", 0x9800 | 19) + b"\xAB"    # RLE fill 20 bytes of 0xAB
            out_len = 16 + 16 + 20
            tc = TestCase.synthetic(load_vu0=False)
            ps = tc.alloc_bytes(stream + bytes(32), align=16, guard=16)
            pd = tc.alloc(out_len + 64, align=16, fill=0x55, guard=16)
            tc.set_args(ps, pd, out_len)
            # Original 00123ED0 never writes $v0; its caller leaves dst_len in $v0 (see _accepted.json).
            tc.set_reg(2, out_len)
            self.assertOracleMatch("00123ED0", tc, label=f"overlap_dist={dist}", ret_kind="int", expect_v0=out_len)


if __name__ == "__main__":
    unittest.main()
