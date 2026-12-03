"""Unit tests for ALL 52 EE syscall stubs, ALL 84 tiny (<=4 insn) naked thunks, and kernel/cache/alarm wrappers.

When porting tiny ASM thunks or wrappers to C, common pitfalls include:
- dropping implicit passthrough arguments ($a0-$a3, $f12-$f15),
- wrong signedness / sign-extension on narrowed parameters,
- missing delay-slot loads/stores,
- breaking EE syscall argument forwarding or return value propagation.
"""
from __future__ import annotations

import os
import re
import unittest
from pathlib import Path

from ps2tr import binary
from tests.oracle import REPO_ROOT, OracleTestCase, TestCase, list_samples


TINY_NON_SYSCALL_84 = [
    "001001D0", "00103BE8", "00103C48", "001075A8", "001077D0", "001077E0", "00107D28", "00107EE0",
    "00109810", "00117AB8", "00118810", "00118A50", "00121720", "00122740", "00122750", "001234B0",
    "001264A0", "00126680", "00126690", "001272C0", "001272D0", "00127540", "00127B00", "00128020",
    "0012ABF0", "0012B370", "0012B380", "0012B390", "0012B800", "0012B870", "0012B880", "0012B8E0",
    "0012B8F0", "0012B970", "0012C1A0", "0012C460", "0012D540", "0012DF10", "00134A40", "001361E0",
    "00154A10", "00154A20", "0015A5E0", "00160170", "00163CA0", "00164360", "0016B070", "0016BCC0",
    "0016FC70", "0016FD20", "0016FD30", "00173D20", "0017BA70", "0017F0D0", "00182FE0", "0019BA80",
    "001A78C0", "001A9E60", "001AB430", "001ABFA0", "001AC700", "001B7BF0", "001B7C00", "001B9AD0",
    "001BE2A0", "001BE430", "001C2A50", "001C2F60", "001C4C90", "001CA060", "001CDD10", "001D01A0",
    "001D0240", "001D28A0", "001D4430", "001D5770", "001D5A40", "001D6070", "001D61A0", "001D6760",
    "001D6790", "001D7650", "001D7790", "001D7BB0",
]


def _discover_tiny_and_syscalls() -> tuple[list[str], list[str]]:
    funcs = binary.functions()
    syscalls: list[str] = []
    work = REPO_ROOT / "work"
    for e in sorted(os.scandir(work), key=lambda x: x.name):
        if not e.is_dir() or not re.fullmatch(r"[0-9A-Fa-f]{8}", e.name):
            continue
        a = e.name.upper()
        fn = funcs.get(int(a, 16))
        if not fn:
            continue
        # discovered from the ORIGINAL instructions (the stubs are C with an inline `syscall` now, not naked)
        ins = binary.original_insns(fn)
        has_sys = any((i.word & 0xFC00003F) == 0x0C for i in ins)
        if has_sys and len(ins) <= 6:
            syscalls.append(a)
    return syscalls, list(TINY_NON_SYSCALL_84)


class TestTinyThunksAndStubs(OracleTestCase):
    def test_all_52_ee_syscall_stubs_forward_args_and_number(self):
        """Synthetically verify ALL 52 EE syscall stubs emit the exact syscall number & forward $a0-$a3."""
        syscalls, _ = _discover_tiny_and_syscalls()
        self.assertGreaterEqual(len(syscalls), 50)
        for addr in syscalls:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args(0x11111111, 0x22222222, 0x33333333, 0x44444444)
            res = self.assertOracleMatch(addr, tc, label="syscall_fwd", ret_kind="int")
            # Confirm at least one syscall event was recorded
            has_sys_ev = any(ev[0] == "syscall" for ev in res.memo.events)
            self.assertTrue(has_sys_ev, f"{addr}: expected syscall event in memo.events")

    def test_all_84_tiny_naked_thunks_and_wrappers(self):
        """Verify ALL 84 tiny (<=4 insn) non-syscall naked functions (81 recorded + 3 synthetic unsampled)."""
        _, tiny_non_sys = _discover_tiny_and_syscalls()
        self.assertGreaterEqual(len(tiny_non_sys), 80)

        for addr in tiny_non_sys:
            if addr == "001ABFA0":
                # Tail-jump thunk `j 0x001ABF00; addiu $a0, $zero, 0x19` (001ABF00 waits on IOP).
                # Stub 0x001ABF00 in synthetic RAM to `jr $ra; move $v0, $a0` so both sides prove
                # the jump target and exact delay-slot argument $a0 == 0x19!
                tc = TestCase.synthetic(load_vu0=False)
                tc.write_u32(0x001ABF00, 0x03E00008)  # jr $ra
                tc.write_u32(0x001ABF04, 0x0080102D)  # move $v0, $a0
                tc.set_args(0xDEADBEEF)
                self.assertOracleMatch(addr, tc, label="tail_j_1abf00_arg_0x19", ret_kind="int", expect_v0=0x19)
                continue
            samples = list_samples(addr)
            if samples:
                for sp in samples[:2]:
                    tc = TestCase.from_sample(addr, sp.name)
                    self.assertOracleMatch(addr, tc, label=sp.stem)
            elif addr == "00118A50":
                # free(ptr) -> 00117E28(_impure_ptr, ptr); test NULL free
                tc = TestCase.synthetic(load_vu0=False)
                tc.set_args(0)
                self.assertOracleMatch(addr, tc, label="free_null", ret_kind="void")
            elif addr == "00122750":
                # jr $ra; por $v0, $zero, $zero -> returns 0 even if incoming $v0 != 0
                tc = TestCase.synthetic(load_vu0=False)
                tc.set_reg(2, 0xDEADBEEF)
                self.assertOracleMatch(addr, tc, label="returns_zero", ret_kind="int", expect_v0=0)
            elif addr == "001A78C0":
                # sceSifExitCmd -> j 0x10B918; nop
                tc = TestCase.synthetic(load_vu0=False)
                self.assertOracleMatch(addr, tc, label="tail_j_10b918", ret_kind="void")
            else:
                self.fail(f"Unsampled tiny naked function {addr} has no synthetic test case")

    def test_kernel_cache_and_alarm_helpers(self):
        """Verify sampled kernel/cache/alarm naked helpers (00109BB8..00109FC8)."""
        for addr in ("00109BB8", "00109C60", "00109E28", "00109EF8", "00109F60", "00109FC8"):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:2]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)


if __name__ == "__main__":
    unittest.main()
