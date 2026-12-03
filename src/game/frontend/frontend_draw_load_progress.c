/* @orig func_00183200 0x00183200 */
#include "ps2types.h"

/*
 * func_00183200
 *
 * Smoothly updates positional tracking state in global variables
 * (D_001F2910 and D_001F2914) towards a target position, then computes
 * normalized progress (0.0 to 1.0) and linearly interpolated parameters
 * to call func_001A1CF0 twice.
 */

extern s32 D_001F2910;
extern s32 D_001F2914;

extern void ui_draw_rect(s32 a0, s32 a1, s32 a2, s32 a3, s32 t0, s32 t1, s32 t2, s32 mode);

void frontend_draw_load_progress(s32 target_pos) {
    s32 diff;
    s32 vel;
    f32 t;
    f32 clamped_t;
    f32 scaled_t;
    f32 interp_t;
    f32 inv_t;

    if (target_pos == 0x400) {
        D_001F2910 = 0x400;
        D_001F2914 = 0;
    } else {
        diff = (target_pos - D_001F2910) << 4;
        vel = D_001F2914;

        if (vel < diff) {
            vel += 7;
            if (diff < vel) {
                vel = diff;
            }
        } else if (diff < vel) {
            vel -= 9;
            if (vel < diff) {
                vel = diff;
            }
        }

        if (vel < 0) {
            vel = 0;
        } else if (vel > 0xD2) {
            vel = 0xD2;
        }

        target_pos = D_001F2910 + (vel >> 4);
        D_001F2910 = target_pos;
        D_001F2914 = vel;
    }

    t = (f32)(s32)(f32)D_001F2910 / 1024.0f;
    if (t < 0.0f) {
        clamped_t = 0.0f;
    } else if (t <= 1.0f) {
        clamped_t = t;
    } else {
        clamped_t = 1.0f;
    }

    ui_draw_rect(0x41, 0x37, 0x32, 0x88, 0x125, 0x179, 0x136, 0);

    scaled_t = clamped_t * 1.2f;
    if (scaled_t < 0.0f) {
        interp_t = 0.0f;
    } else if (scaled_t <= 1.0f) {
        interp_t = scaled_t;
    } else {
        interp_t = 1.0f;
    }

    inv_t = 1.0f - interp_t;

    ui_draw_rect(
        (s32)(interp_t * 160.0f + inv_t * 30.0f),
        (s32)(interp_t * 160.0f + inv_t * 60.0f),
        (s32)(interp_t * 260.0f + inv_t * 180.0f),
        0x88,
        0x125,
        (s32)(clamped_t * 241.0f) + 0x88,
        0x136,
        -0x101
    );
}
