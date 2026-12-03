/* @orig func_00181390 0x00181390 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern s32 actor_pickup_init(s32 a0, s32 a1, s32 a2);
extern s32 actor_pickup_on_collect(s32 a0, s32 a1);
extern s32 actor_pickup_update(s32 a0, s32 a1);
extern s32 scene_queue_object(s32 a0, s32 a1);
extern s32 car_fx_emit_glow_burst(s32 a0);
extern s32 car_fx_orbit_clear(s32 a0);
extern s32 actor_base_dispatch(s32 a0, s32 a1, s32 a2, s32 a3);

/*
 * func_00181390
 *
 * State / event dispatcher for game entity.
 * Checks event code (a0 & 0xff) across a switch table (0..10) and handles
 * state transitions, timers, and default delegation to func_0016D0A0.
 * Note: R5900 128-bit prologue/epilogue saves (sq/lq $ra, $s0-$s3) are standard ABI frames.
 */
s32 actor_pickup_dispatch(s32 a0, s32 a1, s32 a2, s32 a3) {
    u8 *obj = (u8 *)a1;
    u8 *arg2 = (u8 *)a2;
    u32 cmd = (u32)a0 & 0xff;

    switch (cmd) {
    case 1:
        return 0x1b0;

    case 2:
        return actor_pickup_init((s32)obj, (s32)arg2, a3);

    case 3:
        if (*(s32 *)(obj + 0xec) >= 0) {
            return 0;
        }
        if (*(s32 *)(obj + 0x180) != 0) {
            scene_queue_object((s32)(obj + 0x110), -1);
        }
        car_fx_emit_glow_burst((s32)obj);
        break;

    case 5:
        car_fx_orbit_clear((s32)obj);
        break;

    case 6:
        if (*(s32 *)(obj + 0xec) >= 0) {
            *(s32 *)(obj + 0xec) -= (s32)arg2;
            if (*(s32 *)(obj + 0xec) >= 0) {
                return 0;
            }
            *(s16 *)(obj + 0xcc) = *(s16 *)(obj + 0xf2);
        }
        actor_pickup_update((s32)obj, (s32)arg2);
        break;

    case 7:
        if (*(s32 *)(obj + 0xec) < 0) {
            u8 val = *(u8 *)(arg2 + 0xc6);
            if (val == 1) {
                return 1;
            }
            if (val == 7) {
                if ((*(u16 *)(obj + 0xf0) & 2) != 0) {
                    return 0;
                }
                return 1;
            }
        }
        return 0;

    case 8:
        if (*(s32 *)(obj + 0xec) < 0) {
            return actor_pickup_on_collect((s32)obj, (s32)arg2);
        }
        return 0;

    case 10:
        return 0;

    default:
        break;
    }

    return actor_base_dispatch(a0, (s32)obj, (s32)arg2, a3);
}
