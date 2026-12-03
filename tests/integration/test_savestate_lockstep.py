"""Multi-frame full-32MB-RAM savestate lockstep integration tests.

Uses the extracted PCSX2 savestate `work/_ss/c01_*` (32 MB RAM + 16 KB Scratchpad +
4 KB VU0 micro + 4 KB VU0 data) and steps `00143150(car, 1/60)` frame-by-frame in
lockstep comparing:
  - Original ELF (all function bodies restored from SLUS_201.74 + vtable bounce stubs)
  - Current full compiled C build (`work/tree/img`)

Asserts 0-byte divergence across the entire 32 MB RAM over 60-150 consecutive frames!
Guards against cumulative 1-ULP physics drift (like the 0014F6E0 VU0 projection bug),
cross-call `$a0` clobbers (like the 00143150 -> 00137780/00137600 diagonal roll bug),
and multi-frame stunt / auto-flip / boost state machine desyncs.
"""
from __future__ import annotations

import unittest

from tests.oracle import REPO_ROOT, LockstepProxy, run_savestate_lockstep

CAR_C01 = 0x0101FD00
SS_AVAILABLE = (REPO_ROOT / "work" / "_ss" / "c01_eeMemory.bin").exists()


@unittest.skipUnless(SS_AVAILABLE, "work/_ss/c01_* savestate extract not present")
class TestSavestateLockstep(unittest.TestCase):
    def _assert_zero_diffs(self, diffs: list[tuple[int, int, int, int]], scenario: str) -> None:
        if diffs:
            lines = [f"frame={f} @{a:08X}: orig={o:02X} c={c:02X}" for f, a, o, c in diffs[:16]]
            self.fail(f"Savestate lockstep '{scenario}' diverged:\n  " + "\n  ".join(lines))

    def test_lockstep_ground_driving_60_frames(self):
        """60 frames of ground driving with steering & throttle: 0-byte RAM diff."""
        def frame(P: LockstepProxy, n: int) -> None:
            P.put_b(P.car + 0xA14, 0)
            P.put_b(P.car + 0xA15, 0x20 if n > 15 else 0)

        diffs, P = run_savestate_lockstep("c01", CAR_C01, frames=60, frame_fn=frame)
        self._assert_zero_diffs(diffs, "ground_driving_60f")

    def test_lockstep_ramp_launch_backflip_and_landing_boost(self):
        """120 frames: launch car airborne with pitch spin + held backflip input -> scores stunt & lands with 0-byte diff."""
        def setup(P: LockstepProxy) -> None:
            # Launch car upward with clean backflip pitch rate
            P.put_u(P.body + 0x1C, P.u(P.body + 0x1C) | 0x02000000)
            P.put_f(P.body + 0x64, 14.0)   # vy upward
            P.put_f(P.body + 0x80, 5.5)    # pitch ang vel

        def frame(P: LockstepProxy, n: int) -> None:
            if n < 60:
                P.put_b(P.car + 0xA14, 1)      # stunt modifier held
                P.put_b(P.car + 0xA15, 0)      # roll stick neutral
                P.put_b(P.car + 0xA17, 0x81)   # pitch back (-127)

        diffs, P = run_savestate_lockstep("c01", CAR_C01, frames=120, setup_fn=setup, frame_fn=frame)
        self._assert_zero_diffs(diffs, "backflip_launch_120f")
        # Anti-vacuity: verify car actually went airborne and recorded stunt activity or boost
        self.assertGreater(abs(P.f(P.car + 0xA1C)) + P.i(P.car + 0xA28) + P.f(P.car + 0xA38), 0.0)

    def test_lockstep_diagonal_360_roll_landing_forgiveness(self):
        """120 frames: diagonal pitch+roll launch (exact regression scenario for 00143150->00137780/00137600 $a0 bug)."""
        def setup(P: LockstepProxy) -> None:
            P.put_u(P.body + 0x1C, P.u(P.body + 0x1C) | 0x02000000)
            P.put_f(P.body + 0x64, 15.0)
            P.put_f(P.body + 0x80, 4.2)
            P.put_f(P.body + 0x88, 4.8)

        def frame(P: LockstepProxy, n: int) -> None:
            if n < 65:
                P.put_b(P.car + 0xA14, 1)
                P.put_b(P.car + 0xA15, 0x7F)   # full roll
                P.put_b(P.car + 0xA17, 0x81)   # full backflip

        diffs, P = run_savestate_lockstep("c01", CAR_C01, frames=120, setup_fn=setup, frame_fn=frame)
        self._assert_zero_diffs(diffs, "diagonal_360_120f")

    def test_lockstep_failed_roof_landing_and_autoflip_recovery(self):
        """150 frames: launch into inverted roof landing -> fail popup -> auto-flip recovery -> 0-byte RAM diff."""
        def setup(P: LockstepProxy) -> None:
            P.put_u(P.body + 0x1C, P.u(P.body + 0x1C) | 0x02000000)
            P.put_f(P.body + 0x64, 9.0)
            P.put_f(P.body + 0x88, 3.2)  # ~180 deg roll -> lands on roof!

        def frame(P: LockstepProxy, n: int) -> None:
            if n < 30:
                P.put_b(P.car + 0xA14, 1)
                P.put_b(P.car + 0xA15, 0x7F)

        diffs, P = run_savestate_lockstep("c01", CAR_C01, frames=150, setup_fn=setup, frame_fn=frame)
        self._assert_zero_diffs(diffs, "roof_fail_autoflip_150f")


if __name__ == "__main__":
    unittest.main()
