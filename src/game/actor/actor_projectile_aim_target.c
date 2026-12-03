/* @orig func_00182370 0x00182370 */
#include "ps2types.h"

/*
 * func_00182370 (0x00182370)
 * Predicts target position / lookahead point for an object/vehicle, checks for
 * nearby obstacles/cars within a certain radius, adjusts destination via VU0 vector ops
 * if an obstacle is found, and computes delta/direction vector to output parameter.
 */

extern s32 D_001F2270;
extern void *D_001F2280[];
extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal);

s32 actor_projectile_aim_target(f32 time_step, void *obj, f32 *out_dir, f32 *out_base_pos, f32 *out_target_pos) {
    f32 dt;
    f32 pred_x, pred_z;
    f32 obj_base_x, obj_base_z;
    f32 dist_threshold;
    void *nearest_obstacle;
    s32 i;
    u8 *sub_obj;

    dt = (time_step < 0.1f) ? 0.1f : time_step;

    sub_obj = *(u8 **)((u8 *)obj + 0xc);

    obj_base_x = *(f32 *)(sub_obj + 0xd0);
    obj_base_z = *(f32 *)(sub_obj + 0xd8);

    out_base_pos[0] = obj_base_x;
    out_base_pos[1] = *(f32 *)(sub_obj + 0xd4) + 0.3125f;
    out_base_pos[2] = obj_base_z;
    out_base_pos[3] = 1.0f;

    pred_x = obj_base_x + *(f32 *)(sub_obj + 0xc0) * (7.8125f * dt);
    pred_z = obj_base_z + *(f32 *)(sub_obj + 0xc8) * (7.8125f * dt);

    dist_threshold = 4.6875f * dt;

    nearest_obstacle = NULL;
    for (i = 0; i < D_001F2270; i++) {
        void *other = *(void **)((u8 *)D_001F2280[i] + 0xec);
        if (other != obj) {
            u8 *other_sub = *(u8 **)((u8 *)other + 0xc);
            f32 dx = *(f32 *)(other_sub + 0xd0) - pred_x;
            f32 dz = *(f32 *)(other_sub + 0xd8) - pred_z;
            f32 dist = __builtin_sqrtf(dx * dx + dz * dz);
            if (dist < dist_threshold) {
                nearest_obstacle = other;
            }
        }
    }

    if (nearest_obstacle == NULL) {
        s32 ground_found;
        ground_found = 0;

        out_target_pos[0] = pred_x + *(f32 *)(sub_obj + 0x60) * 1.25f;
        out_target_pos[2] = pred_z + *(f32 *)(sub_obj + 0x68) * 1.25f;
        out_target_pos[1] = 0.0f;
        out_target_pos[3] = 1.0f;
        /* original: a0=&ground_found, a1=out_target_pos, a2=NULL; returned height ($f0) -> pos[1] */
        out_target_pos[1] = track_query_ground((u16 **)&ground_found, out_target_pos, NULL);
        if (ground_found == 0) {
            out_target_pos[1] = *(f32 *)(sub_obj + 0xd4);
        }
    } else {
        u8 *obs_sub = *(u8 **)((u8 *)nearest_obstacle + 0xc);
        f32 scale_factor = 3.125f * dt;
        f32 temp_vec[4];

        /*
         * Original uses VU0 macro / cop2 instructions:
         * lqc2, vaddabc, vmaddbc, vmul, vrsqrt, vwaitq, vmulq, etc.
         * Performing: target = pos + dir * 1.0; normalize(dir); target += dir_norm * (3.125 * dt);
         */
        {
            const f32 *vd0 = (const f32 *)(obs_sub + 0x00d0);
            const f32 *v60 = (const f32 *)(obs_sub + 0x0060);
            f32 len2 = v60[0] * v60[0] + v60[1] * v60[1] + v60[2] * v60[2] + v60[3] * v60[3];
            f32 inv = (len2 > 0.0f) ? (1.0f / sqrtf(len2)) : 0.0f;
            for (int k = 0; k < 4; k++) {
                out_target_pos[k] = vd0[k] + v60[k] + (v60[k] * inv) * scale_factor;
            }
        }

        out_target_pos[1] = *(f32 *)(*(u8 **)((u8 *)nearest_obstacle + 0x10) + 0x78);
    }

    out_dir[0] = (out_target_pos[0] - obj_base_x) * 1.0f;
    out_dir[2] = (out_target_pos[2] - obj_base_z) * 1.0f;
    out_dir[1] = (2.0115292f * 1.0f + (out_target_pos[1] - out_base_pos[1])) / 1.0f;
    out_dir[3] = 0.0f;

    return (s32)nearest_obstacle;
}
