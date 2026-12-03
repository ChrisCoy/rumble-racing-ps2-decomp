/* @orig func_00145E40 0x00145E40 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern f32 track_query_ground(s32 *out_status, f32 *vec, s32 unused); /* func_00162670 */

/*
 * func_00145E40
 *
 * Trajectory / raycast intersection simulation loop with gravity/parabolic adjustment.
 * Evaluates points along a path, queries heightfield/terrain at func_00162670,
 * and computes an accumulated weighted time or distance metric.
 */
f32 car_predict_air_time(void *param_1)
{
    f32 pos[4] __attribute__((aligned(16))); /* callee loads it with lqc2 */
    s32 hit_status;
    f32 v_y;
    f32 t_step;
    f32 total_t;
    f32 t0;
    f32 ground_h;
    s32 i;
    u8 *obj_sub;

    hit_status = 0;
    obj_sub = *(u8 **)((u8 *)param_1 + 0xc);
    total_t = 0.0f;

    /*
     * 0x4080bce5 = 4.0230584f (likely g / 2 or vertical acceleration parameter)
     */
    t0 = (*(f32 *)(obj_sub + 0x64) * 2.0f) / 4.0230584f;

    if (t0 > 0.0f) {
        pos[0] = *(f32 *)(obj_sub + 0xd0) + *(f32 *)(obj_sub + 0x60) * t0;
        pos[2] = *(f32 *)(*(u8 **)((u8 *)param_1 + 0xc) + 0xd8) + *(f32 *)(*(u8 **)((u8 *)param_1 + 0xc) + 0x68) * t0;
        pos[1] = *(f32 *)(*(u8 **)((u8 *)param_1 + 0xc) + 0xd4);
        pos[3] = 1.0f;

        ground_h = track_query_ground(&hit_status, pos, 0);
        if (hit_status == 0) {
            goto done;
        }
    } else {
        t0 = 0.0f;
        pos[0] = *(f32 *)(obj_sub + 0xd0);
        pos[2] = *(f32 *)(*(u8 **)((u8 *)param_1 + 0xc) + 0xd8);
        pos[1] = *(f32 *)(*(u8 **)((u8 *)param_1 + 0xc) + 0xd4);
        pos[3] = 1.0f;

        ground_h = track_query_ground(&hit_status, pos, 0);
    }

    v_y = *(f32 *)(*(u8 **)((u8 *)param_1 + 0xc) + 0x64);
    if (v_y > 0.0f) {
        v_y = -v_y;
    }

    for (i = 0; i < 10; i++) {
        f32 diff = pos[1] - ground_h;
        f32 disc = ps2_sqrtf(v_y * v_y + 8.046117f * diff);
        f32 root1 = (v_y + disc) / 4.0230584f;
        f32 root2 = (v_y - disc) / 4.0230584f;

        t_step = (root1 <= root2) ? root2 : root1;

        if (t_step < 0.0f) {
            break;
        }

        pos[0] += *(f32 *)(*(u8 **)((u8 *)param_1 + 0xc) + 0x60) * t_step;
        pos[2] += *(f32 *)(*(u8 **)((u8 *)param_1 + 0xc) + 0x68) * t_step;
        pos[1] += v_y * t_step;
        pos[3] = 1.0f;
        v_y -= t_step * 4.0230584f;

        ground_h = track_query_ground(&hit_status, pos, 0);
        if (hit_status == 0 || pos[1] < ground_h) {
            break;
        }

        total_t += t_step;
    }

done:
    /*
     * 0x3f733333 = 0.95f
     * 0x3f8f5c29 = 1.12f
     */
    return (t0 * 1.12f) + (total_t * 0.95f);
}
