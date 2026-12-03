"""Unit & edge-case tests for PS2 GS, GIF, DMA, SIF, CDVD, and Kernel SDK routines.

Targets (naked & inline-asm SDK functions, incl. previously unsampled & car-select bisect culprits):
- 001001E0 sceGsResetPath         (naked, VIF/GIF/DMA path reset)
- 00100828 sceGsSetDefClear       (naked, 11-arg EABI stack-slot GS clear packet builder)
- 00101900 sceGsSetHalfOffset     (naked, 64-bit XYOFFSET_1/2 half-pixel shift)
- 00100640 sceGsSetDefDrawEnv     (inline-asm, GS draw env packet builder)
- 00100AB0 sceGsSyncPath          (inline-asm, mode!=0 busy bitmask vs mode==0 idle)
- 00100DC8 sceGsSetDefLoadImage   (inline-asm, all PSM modes & coordinates)
- 00100FB0 sceGsSetDefStoreImage  (inline-asm, all PSM modes & coordinates)
- 00101988 sceGsSetDefDrawEnv2    (inline-asm, context 2 draw env)
- 00109AB0 clear_64_set_flags     (naked, 64-bit sd $zero @+0x48 & sw 0x2000 @+0x04)
- 0010A708 QueuePeekReadDone      (naked, UNSAMPLED! broke car-select; wrap vs no-wrap)
- 0010B9B0 sceSifRemoveCmdHandler (naked, broke car-select; system vs user cid)
- 0010BB10 sceSifSendCmd / 0010BB50 isceSifSendCmd (naked, 6-arg -> 7-arg EABI forwarding)
- 0010BCB0 sceSifWriteBackDCache  (naked, cache 0x18 loop: size<=0, unaligned, multi-line)
- 0010C880 sceSifRegisterRpc      (naked, UNSAMPLED! empty queue / 1-node / multi-node append)
- 0010C910 sceSifRemoveRpc        (naked, UNSAMPLED! empty / head / middle / tail / not-found)
- 0010C990 sceSifRemoveRpcQueue   (naked, UNSAMPLED! empty / head / middle / tail / not-found)
- 0010CA18 sceSifGetNextRequest   (naked, UNSAMPLED! empty vs non-empty dequeue)
- 0010CC88 new_iob                (naked, UNSAMPLED! free slot 0 / middle / last / full->NULL)
- 0010FE20 sceCdPosToInt          (naked, UNSAMPLED! BCD M:S:F -> LBA sector)
- 001104C0 sceCdGetReadPos        (naked, UNSAMPLED! broke car-select; init==0 vs init==1)
- 0010BB90 _sceSifCmdIntrHdlr, 0010BD60 sceSifInitRpc, 0010BF48 _sceRpcGetPacket
"""
from __future__ import annotations

import struct
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples


class TestGsDmaSifCdSdk(OracleTestCase):
    # ---- 00100828 sceGsSetDefClear (11-arg EABI!) ----
    def test_sceGsSetDefClear_all_11_args_and_ztest(self):
        """Test 00100828 with all 11 args (8 in regs + 3 on 8-byte stack slots), ztest=0..3, min/max coords & RGBAZ."""
        cases = [
            # (label, ztest, x, y, w, h, r, g, b, a, z)
            ("ztest0_640x448", 0, 0, 0, 640, 448, 0x10, 0x20, 0x30, 0x80, 0x000000),
            ("ztest1_offset", 1, 1728, 1824, 640, 224, 0xFF, 0x00, 0xAA, 0x55, 0xFFFFFF),
            ("ztest2_max_coords", 2, 2047, 2047, 1024, 1024, 0, 0, 0, 0, 0x123456),
            ("ztest3_small", 3, 1, 1, 1, 1, 0x7F, 0x80, 0xFE, 0xFF, 0x800000),
        ]
        for label, ztest, x, y, w, h, r, g, b, a, z in cases:
            tc = TestCase.synthetic(load_vu0=False)
            pkt = tc.alloc(0x80, align=16, fill=0xCC, guard=16)
            # R5900 EABI: 8 int args in $a0-$a3, $t0-$t3; args 9, 10, 11 at 0($sp), 8($sp), 16($sp)
            tc.set_args(pkt, ztest, x, y, w, h, r, g)
            tc.set_stack_arg(0x00, b, width=8)
            tc.set_stack_arg(0x08, a, width=8)
            tc.set_stack_arg(0x10, z, width=8)
            self.assertOracleMatch("00100828", tc, label=label, ret_kind="int", expect_v0=6)

    # ---- 00101900 sceGsSetHalfOffset ----
    def test_sceGsSetHalfOffset_even_odd_fields(self):
        """Test 00101900 with field=0 (no +8) and field=1 (+8 half-pixel Y offset) + various scissor dimensions."""
        for label, field, w, h, cx, cy in [
            ("field0_640x448", 0, 640, 448, 2048, 2048),
            ("field1_640x448", 1, 640, 448, 2048, 2048),
            ("field0_512x224", 0, 512, 224, 1792, 1936),
            ("field1_512x224", 1, 512, 224, 1792, 1936),
            ("field1_odd_dims", 1, 639, 447, 2048, 2048),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            env = tc.alloc(0x80, align=16, guard=16)
            # +0x30 holds SCISSOR_1 register: SCAX1 in bits 16..26, SCAY1 in bits 48..58
            scissor = ((w - 1) << 16) | ((h - 1) << 48)
            tc.write_u64(env + 0x30, scissor)
            tc.set_args(env, cx, cy, field)
            reach = (0x0010196C,) if field else (0x00101978,)
            self.assertOracleMatch("00101900", tc, label=label, ret_kind="void", must_reach=reach)

    # ---- 001001E0 sceGsResetPath ----
    def test_sceGsResetPath(self):
        tc = TestCase.synthetic(load_vu0=False)
        self.assertOracleMatch("001001E0", tc, label="reset_path", ret_kind="void")

    # ---- 00100640, 00101988, 00100DC8, 00100FB0, 00100AB0 (inline-asm GS builders & sync) ----
    def test_gs_draw_load_store_env_builders(self):
        """Test sceGsSetDefDrawEnv, DrawEnv2, LoadImage, StoreImage across PSMCT32/24/16/PSMT8/PSMT4."""
        for addr in ("00100640", "00101988"):
            for psm, w, h, ztest, zpsm in [
                (0x00, 640, 448, 1, 0x31),   # PSMCT32 + PSMZ24
                (0x01, 640, 224, 0, 0x30),   # PSMCT24 + ztest off
                (0x02, 512, 256, 1, 0x32),   # PSMCT16 + PSMZ16
                (0x0A, 320, 224, 1, 0x3A),   # PSMCT16S + PSMZ16S
            ]:
                tc = TestCase.synthetic(load_vu0=False)
                pkt = tc.alloc(0x100, align=16, fill=0xDD, guard=16)
                tc.set_args(pkt, 0, psm, w, h, ztest, zpsm)
                self.assertOracleMatch(addr, tc, label=f"psm={psm:02X}_z={ztest}", ret_kind="int")

        for addr in ("00100DC8", "00100FB0"):
            for psm, dbp, dbw, x, y, w, h in [
                (0x00, 0x100, 10, 0, 0, 256, 128),  # PSMCT32 (fits single GIFtag NLOOP <= 0x7FFF)
                (0x02, 0x200, 4, 16, 32, 256, 128), # PSMCT16
                (0x13, 0x300, 2, 0, 0, 128, 128),   # PSMT8
                (0x14, 0x380, 2, 0, 0, 64, 64),     # PSMT4
            ]:
                tc = TestCase.synthetic(load_vu0=False)
                pkt = tc.alloc(0x100, align=16, fill=0xEE, guard=16)
                tc.set_args(pkt, dbp, dbw, psm, x, y, w, h)
                self.assertOracleMatch(addr, tc, label=f"psm={psm:02X}_{w}x{h}", ret_kind="int")

        # 00100AB0 sceGsSyncPath: mode=0 (blocking wait -> returns 0 when all idle) and mode=1 (non-blocking poll)
        tc_m0 = TestCase.synthetic(load_vu0=False)
        tc_m0.set_io(0x10009000, 0)
        tc_m0.set_io(0x1000A000, 0)
        tc_m0.set_io(0x10003C00, 0)
        tc_m0.set_io(0x10003020, 0)
        tc_m0.set_args(0, 0)
        self.assertOracleMatch("00100AB0", tc_m0, label="mode0_all_idle", ret_kind="int", expect_v0=0)

        for label, d1, d2, v1, gstat in [
            ("all_idle", 0, 0, 0, 0),
            ("dma_ch1_busy", 0x100, 0, 0, 0),
            ("dma_ch2_busy", 0, 0x100, 0, 0),
            ("vif1_busy", 0, 0, 0x3, 0),
            ("gif_busy", 0, 0, 0, 0xC00),
            ("all_busy", 0x100, 0x100, 0x3, 0xC00),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_io(0x10009000, d1)
            tc.set_io(0x1000A000, d2)
            tc.set_io(0x10003C00, v1)
            tc.set_io(0x10003020, gstat)
            tc.set_args(1, 0)
            self.assertOracleMatch("00100AB0", tc, label=label, ret_kind="int")

    # ---- 00109AB0 ----
    def test_00109AB0_64bit_zero_and_flag(self):
        """Verify 00109AB0 zeroes full 64 bits at a1+0x48 (not 32 bits!), writes 0x2000 at a1+4, returns 0."""
        tc = TestCase.synthetic(load_vu0=False)
        obj = tc.alloc(0x60, align=16, fill=0xFF, guard=16)
        tc.set_args(0xDEADBEEF, obj)
        res = self.assertOracleMatch("00109AB0", tc, label="full64_clear", ret_kind="int", expect_v0=0)
        self.assertEqual(res.read_u64(obj + 0x48), 0)
        self.assertEqual(res.read_u32(obj + 4), 0x2000)

    # ---- 0010A708 QueuePeekReadDone (UNSAMPLED naked — broke car-select!) ----
    def test_QueuePeekReadDone_wrap_and_nowrap(self):
        """Exercise both wrap-around (rd == base+0x10+size -> resets to base+0x10) and normal advance."""
        for label, cap, cnt, rd_off, reach in [
            ("advance_mid", 0x40, 5, 0x14, (0x0010A73C,)),
            ("wrap_at_end", 0x40, 1, 0x10 + 0x40 - 1, (0x0010A734, 0x0010A738)),
            ("size_1_wraps", 1, 1, 0x10, (0x0010A734,)),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            q = tc.alloc(0x60, align=16, guard=16)
            tc.write_u32(q + 0, cap)
            tc.write_u32(q + 4, cnt)
            tc.write_u32(q + 8, q + rd_off)
            tc.set_args(q)
            self.assertOracleMatch("0010A708", tc, label=label, ret_kind="void", must_reach=reach)

    # ---- 0010BCB0 sceSifWriteBackDCache ----
    def test_sceSifWriteBackDCache_boundaries(self):
        """Test cache writeback with size<=0 (early exit), unaligned ptr, exact 64B, 65B, 512B."""
        for label, off, size in [
            ("size_zero", 0, 0),
            ("size_neg", 0, -16),
            ("one_byte_aligned", 0, 1),
            ("unaligned_cross_line", 60, 10),
            ("exact_64", 0, 64),
            ("exact_65", 0, 65),
            ("bulk_512", 16, 512),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            buf = tc.alloc(max(size, 64), align=64, offset=off)
            tc.set_args(buf, size)
            self.assertOracleMatch("0010BCB0", tc, label=label, ret_kind="void")

    # ---- 0010C880 / 0010C910 / 0010C990 / 0010CA18 (UNSAMPLED SIF RPC linked-list ops) ----
    def test_sif_rpc_queue_operations_all_list_positions(self):
        """Test RegisterRpc, RemoveRpc, RemoveRpcQueue, and GetNextRequest on empty, 1-node, head, middle, tail, miss."""
        # 1. sceSifRegisterRpc (0010C880): append to empty queue, 1-node queue, 3-node queue
        for n_existing in (0, 1, 3):
            tc = TestCase.synthetic(load_vu0=False)
            q = tc.alloc(0x40, align=16, guard=16)
            nodes = [tc.alloc(0x50, align=16, guard=16) for _ in range(n_existing)]
            for i in range(n_existing):
                nxt = nodes[i + 1] if i + 1 < n_existing else 0
                tc.write_u32(nodes[i] + 0x38, nxt)
            tc.write_u32(q + 8, nodes[0] if nodes else 0)
            new_sd = tc.alloc(0x50, align=16, guard=16)
            tc.set_args(new_sd, 0x80000100, 0x00123450, 0x01C10000, 0x00123460, 0x01C20000, q)
            reach = (0x0010C8CC,) if n_existing == 0 else (0x0010C8D4,)
            self.assertOracleMatch("0010C880", tc, label=f"reg_n={n_existing}", ret_kind="void", must_reach=reach)

        # 2. sceSifRemoveRpc (0010C910): empty, head, middle, tail, not_found
        for case_kind in ("empty", "head", "middle", "tail", "not_found"):
            tc = TestCase.synthetic(load_vu0=False)
            q = tc.alloc(0x40, align=16, guard=16)
            n0 = tc.alloc(0x50, align=16, guard=16)
            n1 = tc.alloc(0x50, align=16, guard=16)
            n2 = tc.alloc(0x50, align=16, guard=16)
            other = tc.alloc(0x50, align=16, guard=16)
            if case_kind == "empty":
                tc.write_u32(q + 8, 0)
                target = n0
            else:
                tc.write_u32(q + 8, n0)
                tc.write_u32(n0 + 0x38, n1)
                tc.write_u32(n1 + 0x38, n2)
                tc.write_u32(n2 + 0x38, 0)
                target = {"head": n0, "middle": n1, "tail": n2, "not_found": other}[case_kind]
            tc.set_args(target, q)
            self.assertOracleMatch("0010C910", tc, label=f"rem_{case_kind}", ret_kind="int")

        # 3. sceSifRemoveRpcQueue (0010C990): head ptr at (0x200000 - 0x7140) + 0x28 = 0x001F8EE8
        head_slot = 0x001F8EC0 + 0x28
        for case_kind in ("empty", "head", "middle", "tail", "not_found"):
            tc = TestCase.synthetic(load_vu0=False)
            q0 = tc.alloc(0x30, align=16, guard=16)
            q1 = tc.alloc(0x30, align=16, guard=16)
            q2 = tc.alloc(0x30, align=16, guard=16)
            other = tc.alloc(0x30, align=16, guard=16)
            if case_kind == "empty":
                tc.write_u32(head_slot, 0)
                target = q0
            else:
                tc.write_u32(head_slot, q0)
                tc.write_u32(q0 + 0x14, q1)
                tc.write_u32(q1 + 0x14, q2)
                tc.write_u32(q2 + 0x14, 0)
                target = {"head": q0, "middle": q1, "tail": q2, "not_found": other}[case_kind]
            tc.set_args(target)
            self.assertOracleMatch("0010C990", tc, label=f"remq_{case_kind}", ret_kind="int")

        # 4. sceSifGetNextRequest (0010CA18): empty queue -> NULL (active=0) vs non-empty -> head (active=1)
        for is_empty in (True, False):
            tc = TestCase.synthetic(load_vu0=False)
            q = tc.alloc(0x30, align=16, guard=16)
            n0 = tc.alloc(0x50, align=16, guard=16)
            n1 = tc.alloc(0x50, align=16, guard=16)
            tc.write_u32(q + 4, 1 if is_empty else 0)
            tc.write_u32(q + 0xC, 0 if is_empty else n0)
            tc.write_u32(n0 + 0x3C, n1)
            tc.set_args(q)
            exp = 0 if is_empty else n0
            reach = (0x0010CA44,) if is_empty else (0x0010CA4C,)
            self.assertOracleMatch("0010CA18", tc, label=f"empty={is_empty}", ret_kind="int", expect_v0=exp, must_reach=reach)

    # ---- 0010CC88 new_iob (UNSAMPLED naked) ----
    def test_new_iob_first_mid_last_and_full(self):
        """Test 0010CC88 scanning the 16-slot IOB table at 0x001F9C10 (stride 0x10): slot 0, slot 7, slot 15, full->NULL."""
        base = 0x00200000 - 0x63F0  # 0x001F9C10
        for label, free_idx in [("slot0", 0), ("slot7", 7), ("slot15", 15), ("all_full", None)]:
            tc = TestCase.synthetic(load_vu0=False)
            for i in range(16):
                tc.write_u32(base + i * 0x10 + 4, 0 if i == free_idx else 0x10000000)
            exp = (base + free_idx * 0x10) if free_idx is not None else 0
            reach = (0x0010CCD0,) if free_idx is not None else (0x0010CCEC,)
            self.assertOracleMatch("0010CC88", tc, label=label, ret_kind="int", expect_v0=exp, must_reach=reach)

    # ---- 0010FE20 sceCdPosToInt (UNSAMPLED naked) ----
    def test_sceCdPosToInt_bcd_boundaries(self):
        """Test BCD (minute, second, sector) -> LBA = ((M*60 + S)*75 + F) - 150 across boundaries."""
        cases = [
            ("lba_0", 0x00, 0x02, 0x00, 0),
            ("lba_1", 0x00, 0x02, 0x01, 1),
            ("one_min", 0x01, 0x00, 0x00, (60 * 75) - 150),
            ("bcd_12_34_56", 0x12, 0x34, 0x56, ((12 * 60 + 34) * 75 + 56) - 150),
            ("bcd_74_59_74", 0x74, 0x59, 0x74, ((74 * 60 + 59) * 75 + 74) - 150),
            ("zero_underflow", 0x00, 0x00, 0x00, -150),
        ]
        for label, m, s, f, exp in cases:
            tc = TestCase.synthetic(load_vu0=False)
            p = tc.alloc_bytes(bytes([m, s, f, 0]), align=16, guard=16)
            tc.set_args(p)
            self.assertOracleMatch("0010FE20", tc, label=label, ret_kind="int", expect_v0_s32=exp)

    # ---- 001104C0 sceCdGetReadPos (UNSAMPLED naked — broke car-select!) ----
    def test_sceCdGetReadPos_both_states(self):
        """Test both init_flag != 1 (-> 0) and init_flag == 1 (-> reads uncached 0x201FABC0)."""
        flag_addr = 0x001E0000 - 0x3FC8  # 0x001DC038
        pos_addr = 0x00200000 - 0x5440   # 0x001FABC0
        # Inactive -> 0
        tc0 = TestCase.synthetic(load_vu0=False)
        tc0.write_u32(flag_addr, 0)
        tc0.write_u32(pos_addr, 0x00012340)
        self.assertOracleMatch("001104C0", tc0, label="inactive", ret_kind="int", expect_v0=0, must_reach=(0x001104E8,))
        # Active -> reads *0x201FABC0
        tc1 = TestCase.synthetic(load_vu0=False)
        tc1.write_u32(flag_addr, 1)
        tc1.write_u32(pos_addr, 0x00054320)
        self.assertOracleMatch("001104C0", tc1, label="active", ret_kind="int", expect_v0=0x00054320, must_reach=(0x001104E0,))

    # ---- Recorded SIF helpers (0010B678, 0010B9B0, 0010BB10, 0010BB50, 0010BB90, 0010BD60, 0010BF48) ----
    def test_sif_recorded_functions(self):
        for addr in ("0010B678", "0010B9B0", "0010BB10", "0010BB50", "0010BB90", "0010BD60", "0010BF48"):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

    # ---- 0010B678 (sceSifInitCmd) one-time init path: recorded samples only hit the already-initialised exit ----
    def test_sceSifInitCmd_init_paths(self):
        """Flag 001DBF74 == 0: table setup, D_STAT/SBUS I/O bits, both 001097B0(0x80000000) branches, and the
        v0 contract (tail call into 0010BB10 / busy flag on the early exit)."""
        def ret(tc, addr, val=0):
            tc.write_u32(addr, 0x03E00008)
            tc.write_u32(addr + 4, 0x24020000 | (val & 0xFFFF))

        def stub_097b0(tc, x):
            # a0 == 4 -> 0x20000 (ready bit); a0 == 2 -> 0x1234; else -> x
            for i, w in enumerate((0x24080004, 0x14880003, 0x00000000, 0x03E00008, 0x3C020002,
                                   0x24080002, 0x14880003, 0x00000000, 0x03E00008, 0x24021234,
                                   0x03E00008, 0x24020000 | (x & 0xFFFF))):
                tc.write_u32(0x001097B0 + i * 4, w)

        for x, dstat, sbus in ((0x5678, 0x20, 0x100), (0, 0, 0), (0x5678, 0, 0), (0, 0x20, 0x100)):
            tc = TestCase.synthetic(load_vu0=False)
            tc.write_u32(0x001DBF74, 0)
            for a in (0x00109620, 0x00109780, 0x00109F60, 0x001097A0):
                ret(tc, a, 0)
            ret(tc, 0x001090B0, 7)
            ret(tc, 0x0010BB10, 0x33)
            stub_097b0(tc, x)
            tc.set_io(0x1000E010, dstat)
            tc.set_io(0x1000C000, sbus)
            self.assertOracleMatch("0010B678", tc, label=f"init x={x:X} dstat={dstat:X} sbus={sbus:X}",
                                   ret_kind="int", expect_v0=0x33,
                                   must_reach=(0x0010B6C0, 0x0010B864 if x == 0 else 0x0010B840))
        tc = TestCase.synthetic(load_vu0=False)
        tc.write_u32(0x001DBF74, 3)
        self.assertOracleMatch("0010B678", tc, label="busy", ret_kind="int", expect_v0=3)


if __name__ == "__main__":
    unittest.main()
