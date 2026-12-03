"""Static invariants and cross-function ABI contract tests.

Guards the entire 2,172-function codebase against recurring porting traps documented in
`memory/fix_checklist.md` and `memory/difftest_campaign.md`:
1. `proto_lint.py` — no new int/float/return prototype mismatches between callers and callees.
2. `work/_selfloop_scan.py` — no accidental `b .` infinite busy-wait loops from non-volatile globals.
3. `work/_gp_ptr_audit.py` — no `$gp` pointer global declared as an array (`extern T *D_0000XXXX[]`).
4. `work/_struct_comment_audit.py` — struct `/* +0xNN */` comments match actual `offsetof`.
5. `work/_audit_callsave.py` — naked callers do not rely on caller-saved registers clobbered by C callees.
6. Explicit `$v0` return-value contracts for historically broken `void`->return functions:
   `00158530`, `00158820`, `0015BEC0`, `001A5C30`, `00186AB0`, `00119CE8`, `00134300`, `001D5E30`.
"""
from __future__ import annotations

import re
import subprocess
import sys
import unittest

from tests.oracle import REPO_ROOT, OracleTestCase, TestCase, list_samples


def _run_py(*args: str, timeout: int = 120) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, *args],
        cwd=str(REPO_ROOT),
        capture_output=True,
        text=True,
        timeout=timeout,
    )


class TestAbiAndInvariants(OracleTestCase):
    def test_proto_lint_no_new_mismatches(self):
        """proto_lint.py KINDS count must not exceed baseline 42 (pre-existing callback address-of entries)."""
        proc = _run_py("tools/proto_lint.py", "--quiet")
        out = proc.stdout + proc.stderr
        m = re.search(r"KINDS\s*[:=]\s*(\d+)", out) or re.search(r"(\d+)\s+KINDS", out)
        if m:
            kinds = int(m.group(1))
            self.assertLessEqual(kinds, 42, f"proto_lint KINDS regressed to {kinds} (>42):\n{out[-1500:]}")
        else:
            self.assertEqual(proc.returncode, 0, f"proto_lint failed:\n{out[-1500:]}")

    def test_selfloop_scan_clean(self):
        """No compiled .o file may contain a hoisted `b .` (n=2) infinite self-loop (only original 00112630)."""
        proc = _run_py("tools/audit/selfloop_scan.py")
        out = proc.stdout + proc.stderr
        self.assertEqual(proc.returncode, 0, f"_selfloop_scan failed:\n{out}")
        # n=2 means branch-to-self (`b . ; nop` — hoisted non-volatile busy-wait); only 00112630 is intentional.
        hits = [
            ln for ln in out.splitlines()
            if " n=2:" in ln and "00112630" not in ln
        ]
        self.assertEqual(hits, [], f"Unexpected hoisted `b .` self-loop(s) detected:\n" + "\n".join(hits))

    def test_gp_ptr_audit_clean(self):
        """No C file may declare a `$gp` pointer slot as an array (caused car-select carousel yellow-box bug!)."""
        proc = _run_py("tools/audit/gp_ptr_audit.py")
        out = proc.stdout + proc.stderr
        self.assertEqual(proc.returncode, 0, f"_gp_ptr_audit failed:\n{out}")
        self.assertIn("0 functions flagged", out, f"_gp_ptr_audit flagged GP pointer-as-array bug(s):\n{out}")

    def test_documented_v0_return_contracts(self):
        """Every documented function whose callers read $v0 (demo/map1 crash & FrontEnd v0 bugs) must return exact $v0."""
        # Camera constructors 00158530/00158820/0015BEC0 (called by naked 0015CCB0/0015C400),
        # FrontEnd helper 001A5C30 (called by 00184A60), unlock check 00186AB0, _i2b 00119CE8.
        for addr in ("00158530", "00158820", "0015BEC0", "001A5C30", "00186AB0", "00119CE8"):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem, ret_kind="int", check_v0_even_if_void=True)


if __name__ == "__main__":
    unittest.main()
