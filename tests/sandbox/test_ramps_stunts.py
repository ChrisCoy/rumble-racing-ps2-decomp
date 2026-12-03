"""Category: stunts — All 7 Sandbox Arena ramps, suspension oscillation, flips, diagonal 360 rolls & fail recovery."""
from __future__ import annotations

from typing import Any

from .harness import SandboxSession, TestContext, Tolerance, register_test


def _run_ramp(s: SandboxSession, ctx: TestContext, x: float, z: float, drive_ticks: int,
              use_nitro: bool = False, shot_tag: str = "air") -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=x, y=0.2, z=z, yaw_deg=0.0)
    if use_nitro:
        # Apply Nitro (id=6) via Trainer Square on item 4
        s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": 6}, close_after=True, settle_ticks=40)
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=drive_ticks, sample_every=100)
    end = s.read_car_telemetry()
    s.capture_shot(ctx, shot_tag)
    max_y = max([p["pos"][1] for p in samples] + [end["pos"][1]])
    max_air = max([p["air_time"] for p in samples] + [end["air_time"]])
    went_airborne = any(p["wheels"] == 0 for p in samples)
    return {
        "max_y": round(max_y, 2),
        "max_air_time": round(max_air, 2),
        "went_airborne": went_airborne,
        "end_z": round(end["pos"][2], 2),
        "upright_end": end["up_y"] > 0.5,
    }


@register_test(
    name="ramp_warmup_kicker",
    category="stunts",
    description="Drive over Center Warmup Stunt Kicker (y=2.8); verifies ramp climb, airtime & landing.",
    tolerances={
        "max_y": Tolerance("abs", 1.2),
        "max_air_time": Tolerance("abs", 0.35),
        "went_airborne": Tolerance("bool"),
        "end_z": Tolerance("abs", 6.0),
        "upright_end": Tolerance("bool"),
    },
)
def test_ramp_warmup_kicker(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    # x=0 passes cleanly down the center gap between Zone A power-up cubes (-4 and +4)
    return _run_ramp(s, ctx, x=0.0, z=-34.0, drive_ticks=4800, use_nitro=True, shot_tag="warmup")


@register_test(
    name="ramp_mega_launch",
    category="stunts",
    description="Boost up 3-segment Mega Stunt Ramp (y=8.0); verifies multi-segment ramp climb & big air.",
    tolerances={
        "max_y": Tolerance("abs", 2.0),
        "max_air_time": Tolerance("abs", 0.5),
        "went_airborne": Tolerance("bool"),
        "end_z": Tolerance("abs", 10.0),
        "upright_end": Tolerance("info"),
    },
)
def test_ramp_mega_launch(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _run_ramp(s, ctx, x=0.0, z=6.0, drive_ticks=6600, use_nitro=True, shot_tag="mega")


@register_test(
    name="ramp_corkscrew_roll",
    category="stunts",
    description="Hit asymmetric Left Corkscrew Kicker (y=4.6/1.4); verifies roll angular impulse.",
    tolerances={
        "max_y": Tolerance("abs", 1.5),
        "went_airborne": Tolerance("bool"),
        "peak_roll_rate": Tolerance("abs", 1.5),
    },
)
def test_ramp_corkscrew_roll(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-36.0, y=0.2, z=-28.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": 6}, close_after=True, settle_ticks=40)
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=4800, sample_every=100)
    s.capture_shot(ctx, "corkscrew")
    max_y = max(p["pos"][1] for p in samples)
    peak_wz = max(abs(p["angvel"][2]) for p in samples)
    return {
        "max_y": round(max_y, 2),
        "went_airborne": any(p["wheels"] == 0 for p in samples),
        "peak_roll_rate": round(peak_wz, 2),
    }


@register_test(
    name="ramp_tabletop_jump",
    category="stunts",
    description="Drive across Right High-Speed Tabletop (up-ramp + flat y=3.6 deck + down-ramp).",
    tolerances={
        "max_y": Tolerance("abs", 1.2),
        "max_air_time": Tolerance("abs", 0.4),
        "went_airborne": Tolerance("info"),
        "end_z": Tolerance("abs", 7.0),
        "upright_end": Tolerance("bool"),
    },
)
def test_ramp_tabletop_jump(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _run_ramp(s, ctx, x=36.0, z=-30.0, drive_ticks=5400, use_nitro=True, shot_tag="tabletop")


@register_test(
    name="ramp_west_spine",
    category="stunts",
    description="Launch over West Double-Sided Spine Jump (y=4.8).",
    tolerances={
        "max_y": Tolerance("abs", 1.5),
        "max_air_time": Tolerance("abs", 0.45),
        "went_airborne": Tolerance("bool"),
        "end_z": Tolerance("abs", 8.0),
        "upright_end": Tolerance("info"),
    },
)
def test_ramp_west_spine(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _run_ramp(s, ctx, x=-66.0, z=2.0, drive_ticks=5400, use_nitro=True, shot_tag="spine")


@register_test(
    name="ramp_east_rhythm_whoops",
    category="stunts",
    description="Drive through East Triple Rhythm Whoops (3 rolling bumps); tests rapid suspension response.",
    tolerances={
        "max_y": Tolerance("abs", 1.2),
        "y_oscillations": Tolerance("abs", 2.0),
        "end_z": Tolerance("abs", 8.0),
        "upright_end": Tolerance("bool"),
    },
)
def test_ramp_east_rhythm_whoops(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=67.0, y=0.2, z=-6.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": 6}, close_after=True, settle_ticks=40)
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=6600, sample_every=120)
    end = s.read_car_telemetry()
    s.capture_shot(ctx, "whoops")
    ys = [p["pos"][1] for p in samples]
    peaks = sum(1 for i in range(1, len(ys) - 1) if ys[i] > 1.2 and ys[i] >= ys[i - 1] and ys[i] > ys[i + 1])
    return {
        "max_y": round(max(ys + [end["pos"][1]]), 2),
        "y_oscillations": peaks,
        "end_z": round(end["pos"][2], 2),
        "upright_end": end["up_y"] > 0.5,
    }


@register_test(
    name="ramp_north_halfpipe",
    category="stunts",
    description="Climb Far-North Giant 3-segment Half-Pipe (y=9.5); verifies steep curve physics.",
    tolerances={
        "max_y": Tolerance("abs", 2.5),
        "reached_high_deck": Tolerance("bool"),
    },
)
def test_ramp_north_halfpipe(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=22.0, y=0.2, z=68.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": 6}, close_after=True, settle_ticks=40)
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=4800, sample_every=100)
    s.capture_shot(ctx, "halfpipe")
    max_y = max(p["pos"][1] for p in samples)
    return {
        "max_y": round(max_y, 2),
        "reached_high_deck": max_y >= 4.0,
    }


@register_test(
    name="stunt_backflip_and_boost",
    category="stunts",
    description="Use Trainer Launch Upward + hold R2+DOWN for full backflip -> verify stunt boost reward.",
    tolerances={
        "max_y": Tolerance("abs", 1.5),
        "got_boost": Tolerance("bool"),
        "peak_boost_tmr": Tolerance("abs", 0.5),
    },
)
def test_stunt_backflip_and_boost(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-40.0, yaw_deg=0.0)
    # Launch upward via Trainer Menu item 7 (auto-closes menu!)
    s.trainer_exec(cursor=7, button="CROSS", close_after=False, settle_ticks=20)
    # Hold R2 + DOWN (backflip; R2 = 0x0002 stunt modifier in 00173F60) while airborne, then release to land
    air_s = s.hold_for_ticks({"R2", "DOWN"}, delta_ticks=1400, ly=255, sample_every=120)
    land_s = s.hold_for_ticks((), delta_ticks=2400, sample_every=120)
    s.capture_shot(ctx, "backflip")
    all_s = air_s + land_s
    peak_boost = max(p["boost_tmr"] for p in all_s)
    return {
        "max_y": round(max(p["pos"][1] for p in all_s), 2),
        "got_boost": peak_boost > 0.1,
        "peak_boost_tmr": round(peak_boost, 2),
    }


@register_test(
    name="stunt_diagonal_360_roll",
    category="stunts",
    description="Regression for 00143150: Launch Upward + R2+UP+RIGHT diagonal roll -> verifies stunt score & boost.",
    tolerances={
        "max_y": Tolerance("abs", 1.5),
        "got_boost": Tolerance("bool"),
        "peak_boost_tmr": Tolerance("abs", 0.5),
    },
)
def test_stunt_diagonal_360_roll(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-20.0, yaw_deg=0.0)
    s.trainer_exec(cursor=7, button="CROSS", close_after=False, settle_ticks=20)
    air_s = s.hold_for_ticks({"R2", "UP", "RIGHT"}, delta_ticks=1400, lx=255, ly=0, sample_every=120)
    land_s = s.hold_for_ticks((), delta_ticks=2400, sample_every=120)
    s.capture_shot(ctx, "diag_roll")
    all_s = air_s + land_s
    peak_boost = max(p["boost_tmr"] for p in all_s)
    return {
        "max_y": round(max(p["pos"][1] for p in all_s), 2),
        "got_boost": peak_boost > 0.1,
        "peak_boost_tmr": round(peak_boost, 2),
    }


@register_test(
    name="stunt_fail_roof_autoflip",
    category="stunts",
    description="Half-roll onto roof -> verify fail popup, NO boost after failed stunt, and auto-flip upright recovery.",
    tolerances={
        "landed_inverted": Tolerance("bool"),
        "no_boost_on_fail": Tolerance("bool"),
        "recovered_upright": Tolerance("bool"),
    },
)
def test_stunt_fail_roof_autoflip(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=0.0, yaw_deg=0.0)
    s.trainer_exec(cursor=7, button="CROSS", close_after=False, settle_ticks=20)
    # Short roll (~180 deg) with R2+RIGHT so car lands upside-down on roof without completing 360
    air_s = s.hold_for_ticks({"R2", "RIGHT"}, delta_ticks=360, lx=255, sample_every=100)
    # Wait with no input so fail popup triggers and auto-flip recovers
    rec_s = s.hold_for_ticks((), delta_ticks=4800, sample_every=160)
    end = s.read_car_telemetry()
    s.capture_shot(ctx, "roof_recover")
    all_s = air_s + rec_s
    min_up_y = min(p["up_y"] for p in all_s)
    peak_boost = max(p["boost_tmr"] for p in rec_s)
    return {
        "landed_inverted": min_up_y < 0.0,
        "no_boost_on_fail": peak_boost < 0.05,
        "recovered_upright": end["up_y"] > 0.7,
    }
