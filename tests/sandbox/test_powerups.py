"""Category: powerups — All 12 power-ups (dedicated cubes, held slots, buffs, debuffs, particles, barrels & HUD timers)."""
from __future__ import annotations

import math
from typing import Any

from .harness import G_P1_CAR_PTR, SandboxSession, TestContext, Tolerance, register_test


@register_test(
    name="powerup_cubes_all_12",
    category="powerups",
    description="Drive through all 12 dedicated Power-Up cubes (Zone A, IDs 0..11); verifies deterministic grant & 2s respawn.",
    tolerances={
        "collected_ids": Tolerance("exact"),
        "all_12_matched": Tolerance("bool"),
        "cube0_respawned": Tolerance("bool"),
    },
)
def test_powerup_cubes_all_12(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=0.0, y=0.2, z=-60.0, yaw_deg=0.0)
    row_x = [-16.0, -10.0, -4.0, 4.0, 10.0, 16.0]
    collected: list[int] = []
    for pid in range(12):
        px = row_x[pid % 6]
        pz = -42.0 if pid < 6 else -32.0
        s.teleport_car(px, 0.2, pz - 3.5, yaw_deg=0.0, settle_ticks=100)
        s.clear_all_buffs()
        s.hold_for_ticks({"CROSS"}, delta_ticks=2200)
        held0 = s.read_car_telemetry()["held"][0]
        collected.append(held0)

    # Verify cube 0 respawned (it was picked up >10s ago; 2s respawn timer)
    pads = s.read_sandbox_pads()["pups"]
    cube0_ready = pads[0]["alive"] and pads[0]["respawn"] <= 0
    return {
        "collected_ids": collected,
        "all_12_matched": collected == list(range(12)),
        "cube0_respawned": cube0_ready,
    }


@register_test(
    name="powerup_held_slots_and_fire",
    category="powerups",
    description="Grant 2 held power-ups into HUD slots (TRIANGLE), fire slot 0 (L1), verify held/HUD slot shift (single-slot path; see powerup_held_slots_expire_together for the 0017F790 hud_slot regression).",
    tolerances={
        "held_after_2_grants": Tolerance("exact"),
        "hud_held_after_2": Tolerance("exact"),
        "held_after_fire0": Tolerance("exact"),
        "hud_held_after_fire0": Tolerance("exact"),
        "fx_after_fire0_has_nitro": Tolerance("bool"),
    },
)
def test_powerup_held_slots_and_fire(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-60.0, yaw_deg=0.0)
    # Grant Nitro (6) into slot 0 and Shield (8) into slot 1 via Trainer TRIANGLE
    s.trainer_exec(cursor=4, button="TRIANGLE", set_vars={"g_powerup_id": 6}, close_after=False, settle_ticks=60)
    s.trainer_exec(cursor=4, button="TRIANGLE", set_vars={"g_powerup_id": 8}, close_after=True, settle_ticks=80)
    t_two = s.read_car_telemetry()
    h_two = s.read_hud_state()
    s.capture_shot(ctx, "two_held")

    # Fire slot 0 (Nitro) with L1
    s.tap("L1", hold_ticks=80, settle_ticks=180)
    t_after = s.read_car_telemetry()
    h_after = s.read_hud_state()
    return {
        "held_after_2_grants": t_two["held"],
        "hud_held_after_2": h_two["held_count"],
        "held_after_fire0": t_after["held"],
        "hud_held_after_fire0": h_after["held_count"],
        "fx_after_fire0_has_nitro": (t_after["fx_mask"] & (1 << 6)) != 0,
    }


@register_test(
    name="powerup_held_slots_expire_together",
    category="powerups",
    description="0017F790 hud_slot regression: both held slots time out on the SAME tick (slot 0 expiry decrements hud_slot, so slot 1 must hit HUD index 0); verify no stale held HUD icon.",
    tolerances={
        "held_after_2_grants": Tolerance("exact"),
        "hud_held_after_2": Tolerance("exact"),
        "held_after_expire": Tolerance("exact"),
        "hud_held_after_expire": Tolerance("exact"),
    },
    expect={"both_slots_cleared": True, "hud_cleared": True},
)
def test_powerup_held_slots_expire_together(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-60.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="TRIANGLE", set_vars={"g_powerup_id": 6}, close_after=False, settle_ticks=60)
    s.trainer_exec(cursor=4, button="TRIANGLE", set_vars={"g_powerup_id": 8}, close_after=True, settle_ticks=80)
    t_two = s.read_car_telemetry()
    h_two = s.read_hud_state()

    # Arm both held-slot countdown timers (car+0x124 / +0x128) to expire on the very next tick
    car = s.r32(G_P1_CAR_PTR)
    s.ws32(car + 0x124, 1)
    s.ws32(car + 0x128, 1)
    s.wait_ticks(120)
    t_after = s.read_car_telemetry()
    h_after = s.read_hud_state()
    return {
        "held_after_2_grants": t_two["held"],
        "hud_held_after_2": h_two["held_count"],
        "held_after_expire": t_after["held"],
        "hud_held_after_expire": h_after["held_count"],
        "both_slots_cleared": t_after["held"] == [-1, -1],
        "hud_cleared": h_after["held_count"] == 0,
    }


@register_test(
    name="powerup_0_bad_gas_debuff",
    category="powerups",
    description="Bad Gas / Blown Engine (id=0): verifies black smoke particles (pe970), top-speed drop, HUD icon & clean 7s expiry.",
    tolerances={
        "fx_bit_active": Tolerance("bool"),
        "car9f4_smoke_bit": Tolerance("bool"),
        "smoke_particles_spawned": Tolerance("bool"),
        "hud_icon_active": Tolerance("bool"),
        "slowed_vs_normal": Tolerance("bool"),
        "fx_cleared_after_8s": Tolerance("bool"),
        "hud_cleared_after_8s": Tolerance("bool"),
    },
    max_img_mad=28.0,
)
def test_powerup_0_bad_gas_debuff(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-95.0, yaw_deg=0.0)
    # Apply Blown Engine debuff via Trainer Enemy Debuff item 5 (idx=0)
    s.trainer_exec(cursor=5, button="CROSS", set_vars={"g_debuff_idx": 0}, close_after=True, settle_ticks=100)
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=2400, sample_every=300)
    mid = s.read_car_telemetry()
    hud_mid = s.read_hud_state()
    s.capture_shot(ctx, "active")

    peak_pe970 = max([p["pe970_cnt"] for p in samples] + [mid["pe970_cnt"]])
    max_spd = max([p["speed"] for p in samples] + [mid["speed"]])

    # Wait out the remaining ~6s so 7.0s Bad Gas expires completely (total ~8.5s)
    s.wait_ticks(7600)
    end = s.read_car_telemetry()
    hud_end = s.read_hud_state()
    s.capture_shot(ctx, "after_expiry")

    return {
        "fx_bit_active": (mid["fx_mask"] & (1 << 0)) != 0,
        "car9f4_smoke_bit": (mid["car9f4"] & 0x40) != 0,
        "smoke_particles_spawned": peak_pe970 > 0,
        "hud_icon_active": hud_mid["active_count"] >= 1,
        "slowed_vs_normal": max_spd < 6.0,
        "fx_cleared_after_8s": (end["fx_mask"] & (1 << 0)) == 0,
        "hud_cleared_after_8s": hud_end["active_count"] == 0,
    }


@register_test(
    name="powerup_1_power_surge",
    category="powerups",
    description="Power Surge (id=1): verifies buff mask, car9F4 aura flag (0x08), speed boost & HUD timer.",
    tolerances={
        "fx_bit_active": Tolerance("bool"),
        "car9f4_surge_bit": Tolerance("bool"),
        "hud_icon_active": Tolerance("bool"),
        "speed_after_2s": Tolerance("abs", 1.2),
    },
)
def test_powerup_1_power_surge(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-95.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 1}, close_after=True, settle_ticks=80)
    s.hold_for_ticks({"CROSS"}, delta_ticks=2400)
    t = s.read_car_telemetry()
    h = s.read_hud_state()
    s.capture_shot(ctx, "surge")
    return {
        "fx_bit_active": (t["fx_mask"] & (1 << 1)) != 0,
        "car9f4_surge_bit": (t["car9f4"] & 0x08) != 0,
        "hud_icon_active": h["active_count"] >= 1,
        "speed_after_2s": round(t["speed"], 2),
    }


@register_test(
    name="powerup_2_freeze_debuff",
    category="powerups",
    description="Freeze (id=2): verifies ice cloud particles (pe914), car9F4 freeze bit (0x80), HUD icon & clean expiry.",
    tolerances={
        "fx_bit_active": Tolerance("bool"),
        "car9f4_freeze_bit": Tolerance("bool"),
        "ice_particles_spawned": Tolerance("bool"),
        "hud_icon_active": Tolerance("bool"),
        "fx_cleared_after_10s": Tolerance("bool"),
        "hud_cleared_after_10s": Tolerance("bool"),
    },
    max_img_mad=28.0,
)
def test_powerup_2_freeze_debuff(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-60.0, yaw_deg=0.0)
    s.trainer_exec(cursor=5, button="CROSS", set_vars={"g_debuff_idx": 2}, close_after=True, settle_ticks=120)
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=1800, sample_every=300)
    mid = s.read_car_telemetry()
    hud_mid = s.read_hud_state()
    s.capture_shot(ctx, "freeze")

    peak_pe914 = max([p["pe914_cnt"] for p in samples] + [mid["pe914_cnt"]])
    # Wait out full ~8s freeze duration + slide-out
    s.wait_ticks(9600)
    end = s.read_car_telemetry()
    hud_end = s.read_hud_state()
    return {
        "fx_bit_active": (mid["fx_mask"] & (1 << 2)) != 0,
        "car9f4_freeze_bit": (mid["car9f4"] & 0x80) != 0,
        "ice_particles_spawned": peak_pe914 > 0,
        "hud_icon_active": hud_mid["active_count"] >= 1,
        "fx_cleared_after_10s": (end["fx_mask"] & (1 << 2)) == 0,
        "hud_cleared_after_10s": hud_end["active_count"] == 0,
    }


@register_test(
    name="powerup_3_bomb_blast",
    category="powerups",
    description="Bomb (id=3): detonate under P1 via Enemy Debuff -> verifies blast launch impulse & projectile throw.",
    tolerances={
        "blast_lifted_car": Tolerance("bool"),
        "max_y": Tolerance("abs", 2.0),
        "proj_actor_spawned": Tolerance("bool"),
    },
)
def test_powerup_3_bomb_blast(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-40.0, yaw_deg=0.0)
    # 1) Throw Bomb projectile (powerup 3, CROSS)
    before_actors = s.read_actor_summary()["total"]
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 3}, close_after=True, settle_ticks=60)
    after_actors = s.read_actor_summary()["total"]
    s.wait_ticks(400)

    # 2) Self-detonate Bomb under P1 (Enemy Debuff idx=3)
    s.trainer_exec(cursor=5, button="CROSS", set_vars={"g_debuff_idx": 3}, close_after=True, settle_ticks=20)
    samples = s.hold_for_ticks((), delta_ticks=1800, sample_every=100)
    s.capture_shot(ctx, "bomb")
    max_y = max(p["pos"][1] for p in samples)
    return {
        "blast_lifted_car": max_y > 1.2,
        "max_y": round(max_y, 2),
        "proj_actor_spawned": after_actors > before_actors,
    }


@register_test(
    name="powerup_4_joker_roll",
    category="powerups",
    description="Joker (id=4): roll random power-up via Trainer SQUARE -> grants a valid ID (0..11) into held slot.",
    tolerances={
        "rolled_valid_id": Tolerance("bool"),
        "hud_held_nonzero": Tolerance("bool"),
    },
)
def test_powerup_4_joker_roll(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-60.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": 4}, close_after=True, settle_ticks=120)
    t = s.read_car_telemetry()
    h = s.read_hud_state()
    return {
        "rolled_valid_id": 0 <= t["held"][0] <= 11,
        "hud_held_nonzero": h["held_count"] >= 1,
    }


@register_test(
    name="powerup_5_twister_launch",
    category="powerups",
    description="Twister (id=5): trigger tornado entity + Enemy Debuff spin-launch -> verifies airborne spin impulse.",
    tolerances={
        "tornado_triggered_ok": Tolerance("bool"),
        "spin_lifted_car": Tolerance("bool"),
        "peak_spin_rate": Tolerance("abs", 2.0),
    },
)
def test_powerup_5_twister_launch(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-40.0, yaw_deg=0.0)
    # Trigger Twister entity
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 5}, close_after=True, settle_ticks=180)
    t_ent = s.read_car_telemetry()
    # Apply Twister Spin-Launch debuff (idx=4)
    s.trainer_exec(cursor=5, button="CROSS", set_vars={"g_debuff_idx": 4}, close_after=False, settle_ticks=20)
    samples = s.hold_for_ticks((), delta_ticks=1800, sample_every=100)
    s.capture_shot(ctx, "twister")
    max_y = max(p["pos"][1] for p in samples)
    peak_w = max(max(abs(p["angvel"][0]), abs(p["angvel"][2])) for p in samples)
    return {
        "tornado_triggered_ok": t_ent["valid"],
        "spin_lifted_car": max_y > 1.2,
        "peak_spin_rate": round(peak_w, 2),
    }


@register_test(
    name="powerup_6_nitro_boost",
    category="powerups",
    description="Nitro (id=6): verifies boost flag (car9F4 0x20), higher top speed than baseline, & HUD timer.",
    tolerances={
        "fx_bit_active": Tolerance("bool"),
        "car9f4_boost_bit": Tolerance("bool"),
        "hud_icon_active": Tolerance("bool"),
        "nitro_speed_2s": Tolerance("abs", 1.2),
        "faster_than_baseline": Tolerance("bool"),
    },
)
def test_powerup_6_nitro_boost(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-95.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 6}, close_after=True, settle_ticks=60)
    s.hold_for_ticks({"CROSS"}, delta_ticks=2400)
    t = s.read_car_telemetry()
    h = s.read_hud_state()
    s.capture_shot(ctx, "nitro")
    return {
        "fx_bit_active": (t["fx_mask"] & (1 << 6)) != 0,
        "car9f4_boost_bit": (t["car9f4"] & 0x20) != 0,
        "hud_icon_active": h["active_count"] >= 1,
        "nitro_speed_2s": round(t["speed"], 2),
        "faster_than_baseline": t["speed"] > 7.5,
    }


@register_test(
    name="powerup_7_oil_slick_barrel_and_slide",
    category="powerups",
    description="Oil Slick (id=7): drop visible oil barrel behind car + apply Oil Slick slide debuff -> verify barrel actor, slide & HUD.",
    tolerances={
        "barrel_actor_spawned": Tolerance("bool"),
        "oil_fx_bit_active": Tolerance("bool"),
        "hud_icon_active": Tolerance("bool"),
        "fx_cleared_after_7s": Tolerance("bool"),
        "hud_cleared_after_7s": Tolerance("bool"),
    },
    max_img_mad=28.0,
)
def test_powerup_7_oil_slick_barrel_and_slide(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-80.0, yaw_deg=0.0)
    # 1) Drop Oil Slick barrel behind car
    before_a = s.read_actor_summary()["total"]
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 7}, close_after=True, settle_ticks=100)
    after_a = s.read_actor_summary()["total"]
    # Drive forward slightly & screenshot so barrel is visible in rear/world
    s.hold_for_ticks({"CROSS"}, delta_ticks=400)
    s.capture_shot(ctx, "barrel_dropped")

    # 2) Apply Oil Slick slide debuff onto P1 (Enemy Debuff idx=1)
    s.trainer_exec(cursor=5, button="CROSS", set_vars={"g_debuff_idx": 1}, close_after=True, settle_ticks=100)
    s.hold_for_ticks({"CROSS", "RIGHT"}, delta_ticks=1200, lx=255)
    mid = s.read_car_telemetry()
    hud_mid = s.read_hud_state()

    # Wait out 6s Oil Slick duration + slide-out
    s.wait_ticks(7200)
    end = s.read_car_telemetry()
    hud_end = s.read_hud_state()
    return {
        "barrel_actor_spawned": after_a > before_a,
        "oil_fx_bit_active": (mid["fx_mask"] & (1 << 7)) != 0,
        "hud_icon_active": hud_mid["active_count"] >= 1,
        "fx_cleared_after_7s": (end["fx_mask"] & (1 << 7)) == 0,
        "hud_cleared_after_7s": hud_end["active_count"] == 0,
    }


@register_test(
    name="powerup_8_shield_and_infinite",
    category="powerups",
    description="Shield (id=8): verifies 3D bubble flag (car9F4 0x2000), Infinite Shield toggle ON/OFF, & HUD cleanup.",
    tolerances={
        "shield_fx_active": Tolerance("bool"),
        "car9f4_shield_bit": Tolerance("bool"),
        "hud_icon_active": Tolerance("bool"),
        "inf_toggle_on_flag": Tolerance("bool"),
        "cleared_after_toggle_off": Tolerance("bool"),
    },
    max_img_mad=28.0,
)
def test_powerup_8_shield_and_infinite(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-60.0, yaw_deg=0.0)
    # Toggle Infinite Shield ON via Trainer Menu item 9
    s.trainer_exec(cursor=9, button="CROSS", close_after=True, settle_ticks=180)
    t_on = s.read_car_telemetry()
    h_on = s.read_hud_state()
    inf_flag = s.rs32(s.sym("g_inf_shield")) != 0
    s.capture_shot(ctx, "shield_on")

    # Toggle Infinite Shield OFF
    s.trainer_exec(cursor=9, button="CROSS", close_after=True, settle_ticks=240)
    t_off = s.read_car_telemetry()
    return {
        "shield_fx_active": (t_on["fx_mask"] & (1 << 8)) != 0,
        "car9f4_shield_bit": (t_on["car9f4"] & 0x2000) != 0,
        "hud_icon_active": h_on["active_count"] >= 1,
        "inf_toggle_on_flag": inf_flag,
        "cleared_after_toggle_off": (t_off["fx_mask"] & (1 << 8)) == 0,
    }


@register_test(
    name="powerup_9_shockwave",
    category="powerups",
    description="Shockwave (id=9): triggers radial blast + speed burst cleanly.",
    tolerances={
        "triggered_cleanly": Tolerance("bool"),
        "speed_after_1s": Tolerance("abs", 1.5),
    },
)
def test_powerup_9_shockwave(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-80.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 9}, close_after=True, settle_ticks=60)
    s.hold_for_ticks({"CROSS"}, delta_ticks=1200)
    t = s.read_car_telemetry()
    s.capture_shot(ctx, "shockwave")
    return {
        "triggered_cleanly": t["valid"] and t["up_y"] > 0.5,
        "speed_after_1s": round(t["speed"], 2),
    }


@register_test(
    name="powerup_10_super_grip",
    category="powerups",
    description="Super Grip (id=10): verifies traction buff mask, car9F4 bit (0x04), sharp turn & HUD timer.",
    tolerances={
        "fx_bit_active": Tolerance("bool"),
        "car9f4_grip_bit": Tolerance("bool"),
        "hud_icon_active": Tolerance("bool"),
        "turn_fwd_x": Tolerance("abs", 0.25),
    },
)
def test_powerup_10_super_grip(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-90.0, y=0.2, z=-75.0, yaw_deg=0.0)
    s.trainer_exec(cursor=4, button="CROSS", set_vars={"g_powerup_id": 10}, close_after=True, settle_ticks=80)
    # The menu's CROSS press sometimes leaks into the game as throttle (seen on RETAIL: speed 2.59 instead of
    # 0.13 here, turn_fwd_x -0.36 instead of -0.15): start the drive at rest on the start point.
    for _ in range(5):
        t = s.read_car_telemetry()
        if t["valid"] and t["speed"] < 0.3 and math.dist(t["pos"], (-90.0, 0.1, -75.0)) < 0.25:
            break
        s.teleport_car(-90.0, 0.2, -75.0, yaw_deg=0.0, settle_ticks=200)
    else:
        raise RuntimeError(f"car never came to rest at the start point: {t}")
    s.hold_for_ticks({"CROSS"}, delta_ticks=1000)
    s.hold_for_ticks({"CROSS", "RIGHT"}, delta_ticks=1400, lx=255)
    t = s.read_car_telemetry()
    h = s.read_hud_state()
    return {
        "fx_bit_active": (t["fx_mask"] & (1 << 10)) != 0,
        "car9f4_grip_bit": (t["car9f4"] & 0x04) != 0,
        "hud_icon_active": h["active_count"] >= 1,
        "turn_fwd_x": round(t["fwd"][0], 2),
    }


@register_test(
    name="powerup_11_storm_cloud",
    category="powerups",
    description="Storm Cloud (id=11): triggers leader cloud entity cleanly without crash.",
    tolerances={
        "triggered_cleanly": Tolerance("bool"),
    },
)
def test_powerup_11_storm_cloud(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-60.0, yaw_deg=0.0)
    s.trainer_exec(cursor=5, button="CROSS", set_vars={"g_debuff_idx": 5}, close_after=True, settle_ticks=240)
    s.hold_for_ticks({"CROSS"}, delta_ticks=1200)
    t = s.read_car_telemetry()
    s.capture_shot(ctx, "storm_cloud")
    return {
        "triggered_cleanly": t["valid"],
    }


@register_test(
    name="powerup_multi_stack_and_clear",
    category="powerups",
    description="Stack 4 buffs/debuffs (Nitro+BadGas+Oil+Freeze) + held slots, then Clear All (item 6) -> full HUD/VFX teardown.",
    tolerances={
        "active_count_stacked": Tolerance("exact"),
        "hud_count_stacked": Tolerance("exact"),
        "fx_mask_after_clear": Tolerance("exact"),
        "held_after_clear": Tolerance("exact"),
        "hud_active_after_clear": Tolerance("exact"),
        "hud_held_after_clear": Tolerance("exact"),
    },
)
def test_powerup_multi_stack_and_clear(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-60.0, yaw_deg=0.0)
    for pid in (6, 0, 7, 2):
        s.trainer_exec(cursor=4, button="SQUARE", set_vars={"g_powerup_id": pid}, close_after=False, settle_ticks=40)
    s.trainer_exec(cursor=4, button="TRIANGLE", set_vars={"g_powerup_id": 1}, close_after=True, settle_ticks=120)
    t_stk = s.read_car_telemetry()
    h_stk = s.read_hud_state()
    s.capture_shot(ctx, "stacked")

    # Clear All Buffs, Debuffs & Slots (Trainer item 6)
    s.clear_all_buffs()
    s.wait_ticks(480)
    t_clr = s.read_car_telemetry()
    h_clr = s.read_hud_state()
    return {
        "active_count_stacked": len(t_stk["active_fx"]),
        "hud_count_stacked": h_stk["active_count"],
        "fx_mask_after_clear": t_clr["fx_mask"],
        "held_after_clear": t_clr["held"],
        "hud_active_after_clear": h_clr["active_count"],
        "hud_held_after_clear": h_clr["held_count"],
    }
