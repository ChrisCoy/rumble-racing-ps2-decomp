"""Category: physics — Driving dynamics, braking, reverse, steering, drifting, walls, classes, cars, teleport & camera."""
from __future__ import annotations

import math
from typing import Any

from .harness import SandboxSession, TestContext, Tolerance, register_test


@register_test(
    name="physics_straight_accel",
    category="physics",
    description="Straight-line full-throttle acceleration & top speed on flat asphalt (4s).",
    tolerances={
        "dist_z": Tolerance("abs", 3.0),
        "max_speed": Tolerance("abs", 0.8),
        "end_speed": Tolerance("abs", 0.8),
        "drift_x": Tolerance("abs", 1.5),
        "grounded_end": Tolerance("bool"),
    },
)
def test_physics_straight_accel(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-95.0, yaw_deg=0.0)
    t0 = s.read_car_telemetry()
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=4800, sample_every=600)
    t1 = s.read_car_telemetry()
    s.capture_shot(ctx, "end")
    max_spd = max([p["speed"] for p in samples] + [t1["speed"]])
    return {
        "dist_z": round(t1["pos"][2] - t0["pos"][2], 2),
        "max_speed": round(max_spd, 2),
        "end_speed": round(t1["speed"], 2),
        "drift_x": round(abs(t1["pos"][0] - t0["pos"][0]), 2),
        "grounded_end": t1["wheels"] == 0xF,
    }


@register_test(
    name="physics_brake_and_reverse",
    category="physics",
    description="Accelerate 2s, full brake to stop (SQUARE), then hold reverse for 1.5s.",
    tolerances={
        "peak_fwd_speed": Tolerance("abs", 0.8),
        "min_stop_speed": Tolerance("abs", 0.6),
        "reversed_dz": Tolerance("abs", 2.5),
        "did_reverse": Tolerance("bool"),
    },
)
def test_physics_brake_and_reverse(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-85.0, yaw_deg=0.0)
    s.hold_for_ticks({"CROSS"}, delta_ticks=2400)
    peak = s.read_car_telemetry()
    # Brake & reverse with SQUARE (hold long enough to stop & reverse >2m)
    brake_samples = s.hold_for_ticks({"SQUARE"}, delta_ticks=5200, sample_every=240)
    end = s.read_car_telemetry()
    min_spd = min([p["speed"] for p in brake_samples] + [end["speed"]])
    max_z = max([p["pos"][2] for p in brake_samples] + [peak["pos"][2]])
    rev_dz = max_z - end["pos"][2]
    return {
        "peak_fwd_speed": round(peak["speed"], 2),
        "min_stop_speed": round(min_spd, 2),
        "reversed_dz": round(rev_dz, 2),
        "did_reverse": rev_dz > 2.0,
    }


@register_test(
    name="physics_steering_left_right",
    category="physics",
    description="Full-left steer arc followed by full-right steer arc; verifies turning radius & yaw.",
    tolerances={
        "left_dx": Tolerance("abs", 3.5),
        "left_fwd_x": Tolerance("abs", 0.25),
        "right_dx": Tolerance("abs", 3.5),
        "right_fwd_x": Tolerance("abs", 0.25),
    },
)
def test_physics_steering_left_right(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    # Left turn from center-east clear lane
    s.reset_to_clean_sandbox(x=90.0, y=0.2, z=-75.0, yaw_deg=0.0)
    p0 = s.read_car_telemetry()["pos"]
    s.hold_for_ticks({"CROSS"}, delta_ticks=1200)
    s.hold_for_ticks({"CROSS", "LEFT"}, delta_ticks=1800, lx=0)
    t_left = s.read_car_telemetry()

    # Right turn from center-west clear lane
    s.teleport_car(-90.0, 0.2, -75.0, yaw_deg=0.0)
    p1 = s.read_car_telemetry()["pos"]
    s.hold_for_ticks({"CROSS"}, delta_ticks=1200)
    s.hold_for_ticks({"CROSS", "RIGHT"}, delta_ticks=1800, lx=255)
    t_right = s.read_car_telemetry()

    return {
        "left_dx": round(t_left["pos"][0] - p0[0], 2),
        "left_fwd_x": round(t_left["fwd"][0], 2),
        "right_dx": round(t_right["pos"][0] - p1[0], 2),
        "right_fwd_x": round(t_right["fwd"][0], 2),
    }


@register_test(
    name="physics_handbrake_drift",
    category="physics",
    description="High-speed corner entry with handbrake (CIRCLE) + hard steer; verifies yaw rate & slide.",
    tolerances={
        "peak_yaw_rate": Tolerance("abs", 0.8),
        "turned_hard": Tolerance("bool"),
        "stayed_upright": Tolerance("bool"),
    },
)
def test_physics_handbrake_drift(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-80.0, yaw_deg=0.0)
    s.hold_for_ticks({"CROSS"}, delta_ticks=2400)
    s1 = s.hold_for_ticks({"CROSS", "CIRCLE", "RIGHT"}, delta_ticks=700, lx=255, sample_every=120)
    s2 = s.hold_for_ticks({"CROSS", "RIGHT"}, delta_ticks=1800, lx=255, sample_every=120)
    samples = s1 + s2
    end = s.read_car_telemetry()
    s.capture_shot(ctx, "drift")
    peak_wy = max(abs(p["angvel"][1]) for p in samples)
    return {
        "peak_yaw_rate": round(peak_wy, 2),
        "turned_hard": end["fwd"][2] < 0.7,
        "stayed_upright": end["up_y"] > 0.7,
    }


@register_test(
    name="physics_wall_collision",
    category="physics",
    description="Drive head-on into the solid North perimeter barrier wall (z=+116); verifies GrFi containment & bounce.",
    tolerances={
        "contained_inside_wall": Tolerance("bool"),
        "impact_speed_drop": Tolerance("bool"),
        "end_z": Tolerance("abs", 4.0),
    },
)
def test_physics_wall_collision(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=95.0, y=0.2, z=92.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": 6}, close_after=True, settle_ticks=40)
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=4200, sample_every=160)
    end = s.read_car_telemetry()
    s.capture_shot(ctx, "wall")
    peak_spd = max(p["speed"] for p in samples)
    max_z = max([p["pos"][2] for p in samples] + [end["pos"][2]])
    return {
        "contained_inside_wall": max_z <= 117.5,
        "impact_speed_drop": end["speed"] < peak_spd * 0.75,
        "end_z": round(end["pos"][2], 2),
    }


@register_test(
    name="physics_car_classes",
    category="physics",
    description="Compare Rookie (0) vs Pro (1) vs Elite (2) acceleration speeds on Car 0 via Trainer Menu.",
    tolerances={
        "rookie_speed": Tolerance("abs", 0.8),
        "pro_speed": Tolerance("abs", 0.8),
        "elite_speed": Tolerance("abs", 0.8),
        "elite_faster_than_rookie": Tolerance("bool"),
    },
    requires_reload_after=True,
)
def test_physics_car_classes(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    speeds: dict[str, float] = {}
    for cls_idx, label in ((0, "rookie"), (1, "pro"), (2, "elite")):
        s.reload_sandbox(track_idx=0, num_cars=1, car_id=0, car_class=cls_idx)
        s.teleport_car(-85.0, 0.2, -95.0, yaw_deg=0.0)
        s.hold_for_ticks({"CROSS"}, delta_ticks=3000)
        speeds[label] = round(s.read_car_telemetry()["speed"], 2)
    return {
        "rookie_speed": speeds["rookie"],
        "pro_speed": speeds["pro"],
        "elite_speed": speeds["elite"],
        "elite_faster_than_rookie": speeds["elite"] > speeds["rookie"] + 0.5,
    }


@register_test(
    name="physics_car_roster_swap",
    category="physics",
    description="Swap through 3 distinct cars (IDs 0, 12, 24) via Trainer Menu; verify clean load & unique handling.",
    tolerances={
        "car0_ok": Tolerance("bool"),
        "car12_ok": Tolerance("bool"),
        "car24_ok": Tolerance("bool"),
        "car12_speed": Tolerance("abs", 0.9),
        "car24_speed": Tolerance("abs", 0.9),
    },
    requires_reload_after=True,
)
def test_physics_car_roster_swap(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    res: dict[str, Any] = {}
    for cid in (0, 12, 24):
        s.reload_sandbox(track_idx=0, num_cars=1, car_id=cid, car_class=0)
        s.teleport_car(-85.0, 0.2, -95.0, yaw_deg=0.0)
        s.hold_for_ticks({"CROSS"}, delta_ticks=2400)
        t = s.read_car_telemetry()
        res[f"car{cid}_ok"] = t["valid"] and t["speed"] > 3.0
        if cid != 0:
            res[f"car{cid}_speed"] = round(t["speed"], 2)
    s.capture_shot(ctx, "car24")
    return res


@register_test(
    name="physics_teleport_save_warp",
    category="physics",
    description="Test Trainer Menu Teleport Save (TRIANGLE) & Warp (X): restores exact 4x4 pose & zeroes velocity.",
    tolerances={
        "warp_err_xyz": Tolerance("abs", 1.5),
        "vel_zeroed": Tolerance("bool"),
        "has_saved_flag": Tolerance("bool"),
    },
)
def test_physics_teleport_save_warp(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-70.0, yaw_deg=0.0)
    saved_pos = s.read_car_telemetry()["pos"]
    # Save via Trainer Menu item 8 + TRIANGLE
    s.trainer_exec(cursor=8, button="TRIANGLE", close_after=True, settle_ticks=60)
    has_saved = s.rs32(s.sym("g_has_saved_pos")) != 0
    # Drive away fast
    s.hold_for_ticks({"CROSS"}, delta_ticks=2400)
    # Warp back via Trainer Menu item 8 + CROSS
    s.trainer_exec(cursor=8, button="CROSS", close_after=True, settle_ticks=120)
    after = s.read_car_telemetry()
    err = math.dist(saved_pos, after["pos"])
    return {
        "warp_err_xyz": round(err, 2),
        "vel_zeroed": after["speed"] < 1.5,
        "has_saved_flag": has_saved,
    }


@register_test(
    name="physics_camera_cycle",
    category="physics",
    description="Cycle camera views (R1/R2) during driving without crashes or physics disruption.",
    tolerances={
        "drove_cleanly": Tolerance("bool"),
        "dist_z": Tolerance("abs", 3.5),
    },
)
def test_physics_camera_cycle(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-85.0, yaw_deg=0.0)
    p0 = s.read_car_telemetry()["pos"]
    for i in range(4):
        s.hold_for_ticks({"CROSS"}, delta_ticks=600)
        s.tap("R2", hold_ticks=60, settle_ticks=60)
        if i == 1:
            s.capture_shot(ctx, "cam_view")
    t1 = s.read_car_telemetry()
    return {
        "drove_cleanly": t1["valid"] and t1["up_y"] > 0.7,
        "dist_z": round(t1["pos"][2] - p0[2], 2),
    }
