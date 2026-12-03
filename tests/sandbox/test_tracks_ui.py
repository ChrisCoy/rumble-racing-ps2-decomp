"""Category: tracks_ui — Trainer Menu UI/suppression, real retail track loads (DA1/SE1/BL1) & Main Menu exit/re-entry."""
from __future__ import annotations

import math
from typing import Any

from .harness import (
    G_FE_CTX_PTR,
    G_IS_FRONTEND,
    G_TRACK_FILENAME,
    SandboxSession,
    TestContext,
    Tolerance,
    register_test,
)


@register_test(
    name="ui_trainer_menu_nav_and_suppress",
    category="tracks_ui",
    description="Open Trainer Menu with SELECT, navigate D-Pad UP/DOWN/LEFT/RIGHT, verify driving input suppression while open & visual A/B parity.",
    tolerances={
        "menu_opened": Tolerance("bool"),
        "cursor_moved_to_4": Tolerance("bool"),
        "powerup_cycled": Tolerance("bool"),
        "car_held_still_while_open": Tolerance("bool"),
        "menu_closed": Tolerance("bool"),
    },
    max_img_mad=18.0,
)
def test_ui_trainer_menu_nav_and_suppress(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-85.0, y=0.2, z=-60.0, yaw_deg=0.0)
    s.open_menu()
    opened = s.rs32(s.sym("g_menu_open")) != 0
    s.ws32(s.sym("g_cursor"), 0)
    s.ws32(s.sym("g_powerup_id"), 6)
    s.wait_ticks(40)

    # Navigate down 4 times via real D-Pad presses to PowerUp row (cursor 4)
    for _ in range(4):
        s.tap("DOWN", hold_ticks=60, settle_ticks=60)
    cur_4 = s.rs32(s.sym("g_cursor")) == 4

    # Cycle RIGHT once via real D-Pad press (6 -> 7)
    s.tap("RIGHT", hold_ticks=60, settle_ticks=60)
    cycled = s.rs32(s.sym("g_powerup_id")) == 7
    s.capture_shot(ctx, "trainer_menu")

    # Input suppression: HOLD full throttle + stick forward for 600 ticks while the menu is open. If
    # mod_race_update_hook stopped zeroing the driving input, the car would drive away and this would fail.
    p_before = s.read_car_telemetry()["pos"]
    s.hold_for_ticks({"CROSS"}, 600, ly=0)
    p_after = s.read_car_telemetry()["pos"]

    s.close_menu()
    closed = s.rs32(s.sym("g_menu_open")) == 0
    return {
        "menu_opened": opened,
        "cursor_moved_to_4": cur_4,
        "powerup_cycled": cycled,
        "car_held_still_while_open": math.dist(p_before, p_after) < 0.8,
        "menu_closed": closed,
    }


@register_test(
    name="ui_proximity_tooltip_render",
    category="tracks_ui",
    description="Park next to Bad Gas Power-Up cube (-16,0,-42) so proximity tooltip renders; verify visual A/B parity.",
    tolerances={
        "parked_near_cube": Tolerance("bool"),
    },
    max_img_mad=22.0,
)
def test_ui_proximity_tooltip_render(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    s.reset_to_clean_sandbox(x=-16.0, y=0.2, z=-45.5, yaw_deg=0.0)
    s.wait_ticks(120)
    t = s.read_car_telemetry()
    s.capture_shot(ctx, "tooltip")
    return {
        "parked_near_cube": t["valid"] and abs(t["pos"][0] - (-16.0)) < 2.0 and abs(t["pos"][2] - (-45.5)) < 2.5,
    }


G_SPAWNER_LIST = 0x001F0188  # list built by RR_HandleCsac (00127550): count, then object pointers


def _read_spawners(s: SandboxSession) -> list[dict[str, int]]:
    """Timed spawners that can still fire (the fields func_001279B0 ticks)."""
    lst = s.r32(G_SPAWNER_LIST)
    out = []
    for i in range(min(max(s.rs32(lst), 0), 64)):
        sub = s.r32(s.r32(lst + 4 + 4 * i) + 4)
        if s.rs16(sub + 0x18) != 0 and (s.rs16(sub + 0x16) & 1) == 0:
            out.append({"interval": s.rs32(sub + 0x0C), "timer": s.rs32(sub + 0x10),
                        "limit": s.rs16(sub + 0x14), "live": s.rs16(sub + 0x1A)})
    return out


def _wait_spawners_settled(s: SandboxSession, t_start: int) -> None:
    """Wait for the point where the actor count no longer depends on the spawners' random start phase.

    RR_HandleCsac starts every timed spawner at rand() % interval on each load, so retail itself has a
    different actor set from run to run. BL1 has two: interval 10000 (its object stays, 185 -> 186 actors)
    and interval 8000 (its object lives about 80 ticks, 186 -> 187 -> 186). One longest interval after
    t_start every spawner has fired; then skip the moments around a firing.
    """
    import time

    longest = max([sp["interval"] for sp in _read_spawners(s)], default=0)
    deadline = time.time() + 60.0
    while time.time() < deadline:
        if s.race_ticks() - t_start > longest and all(
            sp["live"] >= sp["limit"] or 400 <= sp["timer"] <= sp["interval"] - 600 for sp in _read_spawners(s)
        ):
            return
        time.sleep(0.02)
    raise TimeoutError(f"spawners did not settle (longest interval {longest}): {_read_spawners(s)}")


def _test_real_track(s: SandboxSession, ctx: TestContext, track_idx: int, expected_file: str,
                     tag: str) -> dict[str, Any]:
    s.reload_sandbox(track_idx=track_idx, num_cars=1, car_id=0, car_class=0)
    trk_name = s.rstr(G_TRACK_FILENAME, 16)
    p0 = s.read_car_telemetry()["pos"]
    t_start = s.race_ticks()
    samples = s.hold_for_ticks({"CROSS"}, delta_ticks=3600, sample_every=600)
    t1 = s.read_car_telemetry()
    s.capture_shot(ctx, tag)
    _wait_spawners_settled(s, t_start)
    inv = s.read_actor_summary()
    dist = math.dist(p0, t1["pos"])
    max_spd = max([p["speed"] for p in samples] + [t1["speed"]])
    return {
        "track_file": trk_name,
        "track_matched": trk_name.upper() == expected_file.upper(),
        "actor_count": inv["total"],
        "moved_dist": round(dist, 2),
        "max_speed": round(max_spd, 2),
        "still_valid": t1["valid"],
    }


@register_test(
    name="track_real_da1_flip_out",
    category="tracks_ui",
    description="Load retail track DA1.TRK (Flip Out — overhangs, gas station props, sun flare) via Trainer Menu & drive 3s.",
    tolerances={
        "track_file": Tolerance("exact"),
        "track_matched": Tolerance("bool"),
        "actor_count": Tolerance("exact"),
        "moved_dist": Tolerance("abs", 6.0),
        "max_speed": Tolerance("abs", 1.2),
        "still_valid": Tolerance("bool"),
    },
    requires_reload_after=True,
    max_img_mad=30.0,
)
def test_track_real_da1_flip_out(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _test_real_track(s, ctx, track_idx=1, expected_file="DA1.TRK", tag="da1")


@register_test(
    name="track_real_se1_true_grits",
    category="tracks_ui",
    description="Load retail track SE1.TRK (True Grits — Map 1 regression) via Trainer Menu & drive 3s.",
    tolerances={
        "track_file": Tolerance("exact"),
        "track_matched": Tolerance("bool"),
        "actor_count": Tolerance("exact"),
        "moved_dist": Tolerance("abs", 6.0),
        "max_speed": Tolerance("abs", 1.2),
        "still_valid": Tolerance("bool"),
    },
    requires_reload_after=True,
    max_img_mad=30.0,
)
def test_track_real_se1_true_grits(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _test_real_track(s, ctx, track_idx=11, expected_file="SE1.TRK", tag="se1")


@register_test(
    name="track_real_bl1_bad_lands",
    category="tracks_ui",
    description="Load retail track BL1.TRK (So Refined — Bad Lands) via Trainer Menu & drive 3s.",
    tolerances={
        "track_file": Tolerance("exact"),
        "track_matched": Tolerance("bool"),
        "actor_count": Tolerance("exact"),
        "moved_dist": Tolerance("abs", 6.0),
        "max_speed": Tolerance("abs", 1.2),
        "still_valid": Tolerance("bool"),
    },
    requires_reload_after=True,
    max_img_mad=30.0,
)
def test_track_real_bl1_bad_lands(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    return _test_real_track(s, ctx, track_idx=9, expected_file="BL1.TRK", tag="bl1")


@register_test(
    name="ui_exit_to_main_menu_and_reenter",
    category="tracks_ui",
    description="Use Trainer Menu item 10 (Exit to 1P/2P Main Menu), verify Frontend Screen 100 loads, then press SELECT to re-enter Sandbox.",
    tolerances={
        "entered_frontend": Tolerance("bool"),
        "reentered_sandbox": Tolerance("bool"),
    },
    requires_reload_after=True,
)
def test_ui_exit_to_main_menu_and_reenter(s: SandboxSession, ctx: TestContext) -> dict[str, Any]:
    import time

    s.reset_to_clean_sandbox()
    # Select item 10: Exit to Main Menu
    s.open_menu()
    s.ws32(s.sym("g_track_idx"), 0)
    s.ws32(s.sym("g_cursor"), 10)
    s.wait_ticks(40)
    s.tap_wall("CROSS", hold_s=0.15, settle_s=0.5)

    # Wait up to 25s for G_IS_FRONTEND == 1
    entered_fe = False
    t0 = time.time()
    while time.time() - t0 < 25.0:
        if s.r8(G_IS_FRONTEND) == 1:
            entered_fe = True
            break
        time.sleep(0.3)

    if entered_fe:
        # Exiting a race first lands on Player Statistics ("X Advance"); wait for load then press CROSS to reach Screen 100
        time.sleep(4.5)
        t_fe = time.time()
        while time.time() - t_fe < 20.0:
            fe_ptr = s.r32(G_FE_CTX_PTR)
            if 0x00100000 <= fe_ptr < 0x02000000 and s.rs16(fe_ptr + 4) == 100:
                break
            s.tap_wall("CROSS", hold_s=0.18, settle_s=1.0)
        time.sleep(1.5)
        s.capture_shot(ctx, "main_menu")
        # Press SELECT on Screen 100 banner to relaunch Sandbox Arena!
        s.tap_wall("SELECT", hold_s=0.22, settle_s=1.0)
        try:
            s.wait_race_ready(timeout=35.0, min_ticks=5400)
            reentered = s.r8(G_IS_FRONTEND) == 0
            s._in_sandbox_arena = True
        except TimeoutError:
            reentered = False
    else:
        reentered = False

    return {
        "entered_frontend": entered_fe,
        "reentered_sandbox": reentered,
    }
