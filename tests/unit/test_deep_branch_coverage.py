"""Deterministic deep branch-coverage replay suite for low-coverage ASM and pure-C functions.

Replays curated minimal coverage-maximizing mutation vectors stored in:
  - tests/unit/data/branch_vectors.json   (naked & inline ASM functions)
  - tests/unit/data/c_branch_vectors.json (pure-C functions)

Harvested offline by tests/harvest_branch_vectors.py using difftest's C++ FastContext
corpus-guided cmplog mutator, with every vector verified bit-exact Original-vs-C via
OracleTestCase.assertMutatedFastMatch().
"""
from __future__ import annotations

import json
import pathlib
import unittest

from tests.oracle import OracleTestCase

DATA_DIR = pathlib.Path(__file__).resolve().parent / "data"
ASM_DATA_PATH = DATA_DIR / "branch_vectors.json"
C_DATA_PATH = DATA_DIR / "c_branch_vectors.json"

_VEC_CACHE: dict[pathlib.Path, dict[str, list[dict]]] = {}


def _load_vectors(path: pathlib.Path) -> dict[str, list[dict]]:
    if path in _VEC_CACHE:
        return _VEC_CACHE[path]
    if not path.exists():
        return {}
    data = json.loads(path.read_text())
    _VEC_CACHE[path] = data
    return data


class TestDeepBranchCoverage(OracleTestCase):
    def _run_range(self, path: pathlib.Path, lo: int, hi: int) -> None:
        data = _load_vectors(path)
        self.assertTrue(data, f"Missing branch vectors file: {path}")
        addrs = [a for a in sorted(data) if lo <= int(a, 16) < hi]
        for addr in addrs:
            for idx, vec in enumerate(data[addr]):
                self.assertMutatedFastMatch(
                    addr,
                    vec["sample"],
                    vec["muts"],
                    label=f"{vec['sample'][:-5]}_v{idx:02d}",
                    max_insns=1_000_000,
                )

    # ---- ASM (naked + inline __asm__) deep branches ----

    def test_sdk_and_core_engine_deep_branches(self):
        """Replay deterministic branch vectors for low-cov SDK & core engine ASM (00100000..00136FFF)."""
        self._run_range(ASM_DATA_PATH, 0x00100000, 0x00137000)

    def test_car_physics_and_collision_deep_branches(self):
        """Replay deterministic branch vectors for low-cov car physics/collision ASM (00137000..00152FFF)."""
        self._run_range(ASM_DATA_PATH, 0x00137000, 0x00153000)

    def test_world_camera_ai_powerups_deep_branches(self):
        """Replay deterministic branch vectors for low-cov world/camera/AI/powerup ASM (00153000..00182FFF)."""
        self._run_range(ASM_DATA_PATH, 0x00153000, 0x00183000)

    def test_frontend_renderer_and_hud_deep_branches(self):
        """Replay deterministic branch vectors for low-cov frontend/renderer/HUD ASM (00183000..001E0000)."""
        self._run_range(ASM_DATA_PATH, 0x00183000, 0x001E0000)

    # ---- Pure-C deep branches ----

    def test_c_sdk_and_core_engine_deep_branches(self):
        """Replay deterministic branch vectors for low-cov SDK & core engine pure-C (00100000..00136FFF)."""
        self._run_range(C_DATA_PATH, 0x00100000, 0x00137000)

    def test_c_car_physics_and_collision_deep_branches(self):
        """Replay deterministic branch vectors for low-cov car physics/collision pure-C (00137000..00152FFF)."""
        self._run_range(C_DATA_PATH, 0x00137000, 0x00153000)

    def test_c_world_camera_ai_powerups_deep_branches(self):
        """Replay deterministic branch vectors for low-cov world/camera/AI/powerup pure-C (00153000..00182FFF)."""
        self._run_range(C_DATA_PATH, 0x00153000, 0x00183000)

    def test_c_frontend_renderer_and_hud_deep_branches(self):
        """Replay deterministic branch vectors for low-cov frontend/renderer/HUD pure-C (00183000..001E0000)."""
        self._run_range(C_DATA_PATH, 0x00183000, 0x001E0000)


if __name__ == "__main__":
    unittest.main()
