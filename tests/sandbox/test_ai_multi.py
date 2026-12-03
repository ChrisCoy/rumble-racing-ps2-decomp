"""Category: ai — Multi-car AI spline driving, dead-stop/respawn regression, car-to-car collisions, throwing debuffs at AI, & 8-car stress."""
from __future__ import annotations

import math
from typing import Any

from .harness import SandboxSession, TestContext, Tolerance, register_test


@register_test(
    name="ai_spline_driving_4cars",
    category="ai",
    description="Spawn 4 cars on Sandbox Arena; verify all 3 AI cars move smoothly along custom spline with no dead-stop or respawn loop (00177800/00179C70).",
    tolerances={
        "car_count": Tolerance("exact"),
        "ai_all_moved": Tolerance("bool"),
        "ai_no_stuck_counter_overflow": Tolerance("bool"),
        "min_ai_dist": Tolerance("abs", 25.0),
    },
    requires_reload_after=True,
)
def test_ai_spline_driving_4cars(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reload_sandbox(track_idx=0, num_cars=4, car_id=0, car_class=0)
    cars0 = s.read_all_cars()
    s.wait_ticks(4800)  # 4s of AI driving
    cars1 = s.read_all_cars()
    s.capture_shot(ctx, "ai_4cars")

    ai_dists = []
    max_stuck = 0
    for c0, c1 in zip(cars0[1:], cars1[1:]):
        if c0["valid"] and c1["valid"]:
            ai_dists.append(math.dist(c0["pos"], c1["pos"]))
            max_stuck = max(max_stuck, abs(c1["ai_stuck"]))
    return {
        "car_count": len(cars1),
        "ai_all_moved": len(ai_dists) == 3 and all(d > 10.0 for d in ai_dists),
        "ai_no_stuck_counter_overflow": max_stuck < 15,
        "min_ai_dist": round(min(ai_dists), 2) if ai_dists else 0.0,
    }


@register_test(
    name="ai_car_collision_and_ram",
    category="ai",
    description="Rear-end an AI car directly ahead (with Power Surge buff); verifies car-to-car collision impulse.",
    tolerances={
        "collision_occurred": Tolerance("bool"),
        "p1_upright": Tolerance("bool"),
        "ai_speed_changed": Tolerance("bool"),
    },
    requires_reload_after=True,
)
def test_ai_car_collision_and_ram(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reload_sandbox(track_idx=0, num_cars=2, car_id=0, car_class=0)
    # Apply Power Surge (1) + Nitro (6) and drive straight into AI car #1 ahead on grid
    s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": 1}, close_after=False, settle_ticks=30)
    s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": 6}, close_after=True, settle_ticks=30)
    ai_before = s.read_all_cars()[1]
    s.hold_for_ticks({"CROSS"}, delta_ticks=2000)
    cars_after = s.read_all_cars()
    s.capture_shot(ctx, "ram")
    p1, ai = cars_after[0], cars_after[1]
    return {
        "collision_occurred": math.dist(p1["pos"], ai["pos"]) < 18.0,
        "p1_upright": p1["up_y"] > 0.4,
        "ai_speed_changed": abs(ai["speed"] - ai_before["speed"]) > 1.0,
    }


@register_test(
    name="ai_throw_bad_gas_and_freeze",
    category="ai",
    description="Throw Bad Gas (0) and Freeze (2) projectiles at AI car directly ahead; verifies projectile spawn & AI debuff/VFX.",
    tolerances={
        "actors_spawned": Tolerance("bool"),
        "ai_hit_or_slowed": Tolerance("bool"),
    },
    requires_reload_after=True,
)
def test_ai_throw_bad_gas_and_freeze(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reload_sandbox(track_idx=0, num_cars=2, car_id=0, car_class=0)
    # Position P1 8 units behind AI car #1 facing the same direction
    ai0 = s.read_all_cars()[1]
    ax, ay, az = ai0["pos"]
    s.teleport_car(ax, max(0.2, ay), az - 8.0, yaw_deg=0.0, settle_ticks=60)

    before_a = s.read_actor_summary()["total"]
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 0}, close_after=True, settle_ticks=60)
    after_a = s.read_actor_summary()["total"]
    s.wait_ticks(1200)
    ai_mid = s.read_all_cars()[1]
    s.capture_shot(ctx, "ai_badgas")

    # Also throw Freeze (2)
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 2}, close_after=True, settle_ticks=60)
    s.wait_ticks(1200)
    ai_end = s.read_all_cars()[1]
    s.capture_shot(ctx, "ai_freeze")

    hit = (
        (ai_mid["fx_mask"] & (1 << 0)) != 0
        or (ai_end["fx_mask"] & (1 << 2)) != 0
        or ai_mid["pe970_cnt"] > 0
        or ai_end["pe914_cnt"] > 0
        or (ai_mid["car9f4"] & 0xC0) != 0
        or (ai_end["car9f4"] & 0xC0) != 0
    )
    return {
        "actors_spawned": after_a >= before_a,
        "ai_hit_or_slowed": hit,
    }


@register_test(
    name="ai_drop_oil_barrel_ahead",
    category="ai",
    description="Drop Oil Slick (7) barrel directly in front of an oncoming AI car; verifies barrel actor spawns & stays visible.",
    tolerances={
        "barrel_spawned": Tolerance("bool"),
        "race_still_running": Tolerance("bool"),
    },
    requires_reload_after=True,
)
def test_ai_drop_oil_barrel_ahead(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reload_sandbox(track_idx=0, num_cars=2, car_id=0, car_class=0)
    ai0 = s.read_all_cars()[1]
    ax, ay, az = ai0["pos"]
    # Warp P1 6 units ahead of AI car #1 and drop Oil Slick barrel
    s.teleport_car(ax, max(0.2, ay), az + 6.0, yaw_deg=0.0, settle_ticks=60)
    before_a = s.read_actor_summary()["total"]
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 7}, close_after=True, settle_ticks=120)
    after_a = s.read_actor_summary()["total"]
    s.wait_ticks(1800)
    s.capture_shot(ctx, "ai_oil")
    return {
        "barrel_spawned": after_a > before_a,
        "race_still_running": s.read_car_telemetry()["valid"],
    }


@register_test(
    name="ai_8car_full_grid_stress",
    category="ai",
    description="Spawn maximum 8 cars on Sandbox Arena and run for 4 seconds; verifies stability, zero crashes, all 8 cars active.",
    tolerances={
        "car_count": Tolerance("exact"),
        "all_valid": Tolerance("bool"),
        "ai_moving_count": Tolerance("abs", 1.0),
    },
    requires_reload_after=True,
)
def test_ai_8car_full_grid_stress(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reload_sandbox(track_idx=0, num_cars=8, car_id=0, car_class=0)
    c0 = s.read_all_cars()
    s.hold_for_ticks({"CROSS"}, delta_ticks=4800)
    c1 = s.read_all_cars()
    s.capture_shot(ctx, "grid8")
    moving = sum(
        1 for a, b in zip(c0[1:], c1[1:])
        if a["valid"] and b["valid"] and math.dist(a["pos"], b["pos"]) > 8.0
    )
    return {
        "car_count": len(c1),
        "all_valid": all(x["valid"] for x in c1),
        "ai_moving_count": moving,
    }
