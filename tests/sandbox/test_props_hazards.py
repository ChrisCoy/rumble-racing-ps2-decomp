"""Category: props — Ground hazard mines (Zone B), Golden Easter Eggs (Zone C), Stunt Bonuses (Zone D), Destructible Props (Zone E) & Actor Visibility."""
from __future__ import annotations

from typing import Any

from .harness import SandboxSession, TestContext, Tolerance, register_test


def _test_hazard_mine(s: SandboxSession, ctx: TestContext, pad_idx: int, hx: float, expected_fx_bit: int | None,
                      tag: str) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=hx, y=0.2, z=-53.0, yaw_deg=0.0)
    before = s.read_sandbox_pads()["hazards"][pad_idx]
    s.capture_shot(ctx, f"{tag}_before")
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=2600, sample_every=120)
    if expected_fx_bit is None:
        # Capture post-detonation airborne arc for Bomb mine
        samples += s.hold_for_ticks((), delta_ticks=600, sample_every=100)
    after = s.read_sandbox_pads()["hazards"][pad_idx]
    car = s.read_car_telemetry()
    s.capture_shot(ctx, f"{tag}_hit")

    # Wait 3.5s (4200 ticks) for 180-frame auto-respawn
    s.wait_ticks(4400)
    respawned = s.read_sandbox_pads()["hazards"][pad_idx]
    out: dict[str, Any] = {
        "mine_alive_before": before["alive"],
        "mine_triggered": not after["alive"],
        "mine_respawned_3s": respawned["alive"],
    }
    if expected_fx_bit is not None:
        out["applied_debuff"] = any((p["fx_mask"] & (1 << expected_fx_bit)) != 0 for p in samples) or (
            (car["fx_mask"] & (1 << expected_fx_bit)) != 0
        )
    else:
        out["blast_lifted"] = max(p["pos"][1] for p in samples) > 1.0
    return out


@register_test(
    name="hazard_mine_bad_gas",
    category="props",
    description="Drive physically into Zone B Bad Gas Mine (12,0,-48); verifies trigger, debuff & 3s auto-respawn.",
    tolerances={
        "mine_alive_before": Tolerance("bool"),
        "mine_triggered": Tolerance("bool"),
        "mine_respawned_3s": Tolerance("bool"),
        "applied_debuff": Tolerance("bool"),
    },
)
def test_hazard_mine_bad_gas(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _test_hazard_mine(s, ctx, pad_idx=0, hx=12.0, expected_fx_bit=0, tag="badgas_mine")


@register_test(
    name="hazard_mine_oil_slick",
    category="props",
    description="Drive physically into Zone B Oil Slick Mine (17,0,-48); verifies visible oil can, slide debuff & 3s respawn.",
    tolerances={
        "mine_alive_before": Tolerance("bool"),
        "mine_triggered": Tolerance("bool"),
        "mine_respawned_3s": Tolerance("bool"),
        "applied_debuff": Tolerance("bool"),
    },
    # Note: Oil Slick spin direction (+/-pi/2 in 001463D0) is RNG (func_00127E70 & 1), so post-spin camera angle varies.
)
def test_hazard_mine_oil_slick(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _test_hazard_mine(s, ctx, pad_idx=1, hx=17.0, expected_fx_bit=7, tag="oil_mine")


@register_test(
    name="hazard_mine_freeze",
    category="props",
    description="Drive physically into Zone B Freeze Mine (22,0,-48); verifies trigger, freeze debuff & 3s respawn.",
    tolerances={
        "mine_alive_before": Tolerance("bool"),
        "mine_triggered": Tolerance("bool"),
        "mine_respawned_3s": Tolerance("bool"),
        "applied_debuff": Tolerance("bool"),
    },
)
def test_hazard_mine_freeze(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _test_hazard_mine(s, ctx, pad_idx=2, hx=22.0, expected_fx_bit=2, tag="freeze_mine")


@register_test(
    name="hazard_mine_bomb",
    category="props",
    description="Drive physically into Zone B Explosive Bomb Mine (27,0,-48); verifies detonation lift & 3s respawn.",
    tolerances={
        "mine_alive_before": Tolerance("bool"),
        "mine_triggered": Tolerance("bool"),
        "mine_respawned_3s": Tolerance("bool"),
        "blast_lifted": Tolerance("bool"),
    },
)
def test_hazard_mine_bomb(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _test_hazard_mine(s, ctx, pad_idx=3, hx=27.0, expected_fx_bit=None, tag="bomb_mine")


@register_test(
    name="prop_golden_easter_eggs",
    category="props",
    description="Bowl through Zone C Golden Easter Eggs (-26,-20,-14 @ Z=-48); verifies smash & 5s auto-respawn.",
    tolerances={
        "eggs_alive_before": Tolerance("exact"),
        "eggs_smashed_count": Tolerance("abs", 1.0),
        "eggs_respawned_5s": Tolerance("exact"),
    },
    max_img_mad=28.0,
)
def test_prop_golden_easter_eggs(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-32.0, y=0.2, z=-48.0, yaw_deg=90.0)
    before = sum(1 for e in s.read_sandbox_pads()["eggs"][:3] if e["alive"])
    s.capture_shot(ctx, "eggs_before")
    s.hold_for_ticks({"CROSS"}, delta_ticks=4800)
    # Wait ~1.2s so smashed egg debris timers finish and alive drops to False for all hit eggs
    s.wait_ticks(1400)
    after_alive = sum(1 for e in s.read_sandbox_pads()["eggs"][:3] if e["alive"])
    s.capture_shot(ctx, "eggs_smashed")
    # Wait 5.5s (6600 ticks) for 300-frame auto-respawn
    s.wait_ticks(7200)
    respawned = sum(1 for e in s.read_sandbox_pads()["eggs"][:3] if e["alive"])
    return {
        "eggs_alive_before": before,
        "eggs_smashed_count": before - after_alive,
        "eggs_respawned_5s": respawned,
    }


@register_test(
    name="prop_stunt_time_bonuses",
    category="props",
    description="Drive through Zone D Stunt Time Bonus pickups (-6,0,-48 & +6,0,-48); verifies collection without crash.",
    tolerances={
        "passed_through_cleanly": Tolerance("bool"),
        "actors_before": Tolerance("exact"),
        "actors_after": Tolerance("exact"),
    },
)
def test_prop_stunt_time_bonuses(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-6.0, y=0.2, z=-53.0, yaw_deg=0.0)
    before = s.read_actor_summary()["total"]
    s.hold_for_ticks({"CROSS"}, delta_ticks=2800)
    s.capture_shot(ctx, "stunt_bonus")
    after = s.read_actor_summary()["total"]
    t = s.read_car_telemetry()
    return {
        "passed_through_cleanly": t["valid"] and t["pos"][2] > -46.0,
        "actors_before": before,
        "actors_after": after,
    }


@register_test(
    name="prop_destructible_bowling_alley",
    category="props",
    description="Smash through Zone E Destructible Track Props bowling lane (x=46, z=-40..-22); verifies actor smash & debris.",
    tolerances={
        "actors_before": Tolerance("exact"),
        "props_destroyed": Tolerance("abs", 1.0),
        "drove_through_lane": Tolerance("bool"),
    },
    requires_reload_after=True,
    max_img_mad=28.0,
)
def test_prop_destructible_bowling_alley(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=46.0, y=0.2, z=-48.0, yaw_deg=0.0)
    before = s.read_actor_summary()["total"]
    s.capture_shot(ctx, "bowling_before")
    s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": 6}, close_after=True, settle_ticks=40)
    s.hold_for_ticks({"CROSS"}, delta_ticks=4400)
    s.wait_ticks(600)
    after = s.read_actor_summary()["total"]
    t = s.read_car_telemetry()
    s.capture_shot(ctx, "bowling_after")
    return {
        "actors_before": before,
        "props_destroyed": max(0, before - after),
        "drove_through_lane": t["pos"][2] > -20.0,
    }


@register_test(
    name="prop_arena_actor_inventory",
    category="props",
    description="Verify total actor count, actor type distribution, and ALWAYS_VISIBLE flag parity on fresh Sandbox Arena.",
    tolerances={
        "total_actors": Tolerance("exact"),
        "all_visible": Tolerance("bool"),
        "by_type": Tolerance("exact"),
        "pups_alive": Tolerance("exact"),
        "hazards_alive": Tolerance("exact"),
        "eggs_alive": Tolerance("exact"),
    },
)
def test_prop_arena_actor_inventory(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reload_sandbox(track_idx=0, num_cars=1, car_id=0, car_class=0)
    inv = s.read_actor_summary()
    pads = s.read_sandbox_pads()
    s.capture_shot(ctx, "arena_spawn")
    return {
        "total_actors": inv["total"],
        "all_visible": inv["visible"] == inv["total"],
        "by_type": inv["by_type"],
        "pups_alive": sum(1 for p in pads["pups"] if p["alive"]),
        "hazards_alive": sum(1 for h in pads["hazards"] if h["alive"]),
        "eggs_alive": sum(1 for e in pads["eggs"] if e["alive"]),
    }
