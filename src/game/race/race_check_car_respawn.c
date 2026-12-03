/* @orig func_00179C70 0x00179C70 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern f32 track_query_ground(u32 arg0, void *arg1, u32 arg2);
extern s16 track_ai_find_nearest_node(void *arg0, s32 arg1);
extern void car_respawn_at_node(s32 arg0);
extern s16 ai_pick_next_track_branch(void *arg0, s16 arg1);

/*
 * External math intrinsic for sqrtf
 */
extern f32 sqrtf(f32);

/*
 * race_check_car_respawn - check whether a car is off-track and respawn it at the
 * nearest track node if so. Updates the car's nearest-node and branch tracking.
 * `car` is the car object; state is written into the car/node structs.
 */
void race_check_car_respawn(u8 *car)
{
    f32 ground_height;
    f32 car_height;
    s32 count;
    u8 *node;
    s16 nearest_node;
    s16 next_branch;

    if (*(s32 *)(car + 0x10c) != 0) {
        return;
    }

    /* 0x162670(0, car + 0x40, 0) */
    ground_height = track_query_ground(0, car + 0x40, 0);

    car_height = *(f32 *)(car + 0xd8);
    node = *(u8 **)(car + 0x158);

    /* 0x3fc03d22 = 1.5018656f; 0x4028357d = 2.6282647f
     * Original 00179CBC..00179CF4: count=1; if (car_height > 1.5018656f) count=2; else if (car_height > 2.6282647f) count=3; */
    count = 1;
    if (car_height > 1.5018656f) {
        count = 2;
    } else if (car_height > 2.6282647f) {
        count = 3;
    }

    if (*(s32 *)(node + 0x58) >= 0x2a31) {
        if (car_height < 1.5018656f) {
            count = 0;
        }
    }

    nearest_node = track_ai_find_nearest_node(car + 0x40, 1);

    /* 0xc7800000 = -65536.0f */
    if (ground_height == -65536.0f || count < *(s8 *)(node + 0x39)) {
        if ((*(u32 *)(car + 0x120) & 0x804) == 0) {
            car_respawn_at_node(*(s32 *)(car + 0xec));
            *(s32 *)(node + 0x5c) = -1;
            /* Original 00179D94: sb $v0, 0x39($s0) executes in the delay slot of jal 0x175000
             * while $v0 is still -1 (0xFF) from 00179D80, so the trailing += 1 resets it to 0. */
            *(s8 *)(node + 0x39) = -1;
            nearest_node = track_ai_find_nearest_node(car + 0x40, 1);
            *(s32 *)(node + 0x58) = 0;
        }
    }

    if (nearest_node != *(s16 *)(node + 0x4e)) {
        *(s32 *)(node + 0x58) = 0;
        *(s16 *)(node + 0x4c) = nearest_node;
        *(s16 *)(node + 0x4e) = nearest_node;
    }

    next_branch = ai_pick_next_track_branch(car, nearest_node);
    if (next_branch != *(s16 *)(node + 0x50)) {
        *(s16 *)(node + 0x50) = next_branch;
        *(s16 *)(node + 0x56) = -1;
        *(s16 *)(node + 0x54) = -1;
        *(s16 *)(node + 0x52) = -1;
    }

    *(s8 *)(node + 0x39) += 1;

    {
        s16 idx1 = *(s16 *)(node + 0x4e);
        s16 idx2 = *(s16 *)(node + 0x50);
        u8 *node_base = *(u8 **)(node + 0x10);
        u8 *pt1 = node_base + ((s32)idx1 << 5);
        u8 *pt2 = node_base + ((s32)idx2 << 5);
        f32 dz = *(f32 *)(pt2 + 0xc) - *(f32 *)(pt1 + 0xc);
        f32 dx = *(f32 *)(pt2 + 0x4) - *(f32 *)(pt1 + 0x4);

        /* sqrt.s of (dz*dz + dx*dx) using MMI/FPU madd.s or standard expression */
        *(f32 *)(node + 0x1c) = sqrtf(dx * dx + dz * dz);
    }
}
