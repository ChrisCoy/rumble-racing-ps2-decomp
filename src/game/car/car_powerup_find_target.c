/* @orig func_00146C30 0x00146C30 */
#include "ps2types.h"

/*
 * func_00146C30
 * Target: 0x00146C30
 * Scans nearby objects/vehicles to find the closest valid target or extrapolate
 * predicted positions, writing computed position and velocity vectors.
 * EABI: car/out_* arrive in $a0-$a3, dt in $f13, arg2_f in $f14; $f12 is passed by callers but unused.
 */

extern s32 D_00000B80;
extern void *D_00000B90[];

extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal);

s32 car_powerup_find_target(f32 unused_f12, f32 dt, f32 arg2_f, void *car, f32 *out_vel, f32 *out_pos, f32 *out_pred) {
    f32 inv_dt = 1.0f / dt;
    s32 hit_flag = 0;
    u8 *car_ptr = (u8 *)car;
    u8 *car_c = *(u8 **)(car_ptr + 0xc);

    f32 car_x = *(f32 *)(car_c + 0xd0);
    f32 car_z = *(f32 *)(car_c + 0xd8);
    f32 car_dir_x = *(f32 *)(car_c + 0xc0);
    f32 car_dir_z = *(f32 *)(car_c + 0xc8);

    out_pos[0] = car_x;
    out_pos[1] = *(f32 *)(car_c + 0xd4) + 0.3125f;
    out_pos[2] = car_z;
    out_pos[3] = 1.0f;

    f32 min_dist = 25.0f;
    u8 *target = 0;

    for (s32 i = 0; i < D_00000B80; i++) {
        u8 *candidate_entry = (u8 *)D_00000B90[i];
        u8 *cand = *(u8 **)(candidate_entry + 0xec);

        if (cand == car_ptr) {
            continue;
        }

        u8 *car_team_info = *(u8 **)(car_ptr + 0xa08);
        u8 *cand_team_info = *(u8 **)(cand + 0xa08);

        if (car_team_info[0xc8] != cand_team_info[0xc8]) {
            u8 *cand_c = *(u8 **)(cand + 0xc);
            f32 dx = *(f32 *)(cand_c + 0xd0) - car_x;
            f32 dy = *(f32 *)(cand_c + 0xd4) - *(f32 *)(car_c + 0xd4);
            f32 dz = *(f32 *)(cand_c + 0xd8) - car_z;

            f32 dist2_xz = dz * dz + dx * dx;
            f32 dist_xz = __builtin_sqrtf(dist2_xz);

            if (dist_xz < 0.01f || (car_dir_z * (dz / dist_xz) + car_dir_x * (dx / dist_xz)) > 0.0f) {
                f32 dist_3d = __builtin_sqrtf(dist2_xz + dy * dy * 2.0f);
                if (dist_3d < min_dist) {
                    min_dist = dist_3d;
                    target = cand;
                }
            }
        }
    }

    if (target == 0) {
        f32 vel_z = *(f32 *)(car_c + 0x68);
        f32 vel_x = *(f32 *)(car_c + 0x60);

        out_pred[0] = car_x + car_dir_x * 25.0f * 0.5f + vel_x * dt;
        out_pred[2] = car_z + car_dir_z * 25.0f * 0.5f + vel_z * dt;
        out_pred[1] = 0.0f;

        out_pred[3] = 1.0f;
        out_pred[1] = track_query_ground((u16 **)&hit_flag, out_pred, 0);

        if (hit_flag == 0) {
            out_pred[1] = *(f32 *)(car_c + 0xd4);
        }
    } else {
        /*
         * COP2 / Vector Unit macro instructions in original code:
         * Extrapolates target position and copies height from target + 0x10.
         */
        u8 *tgt_c = *(u8 **)(target + 0xc);
        f32 *tgt_pos = (f32 *)(tgt_c + 0xd0);
        f32 *tgt_vel = (f32 *)(tgt_c + 0x60);
        f32 *tgt_acc = *(f32 **)(target + 0xa08);

        out_pred[0] = tgt_pos[0] + tgt_vel[0] * 1.0f + tgt_acc[0] * arg2_f;
        out_pred[1] = tgt_pos[1] + tgt_vel[1] * 1.0f + tgt_acc[1] * arg2_f;
        out_pred[2] = tgt_pos[2] + tgt_vel[2] * 1.0f + tgt_acc[2] * arg2_f;
        out_pred[3] = 1.0f;

        u8 *tgt_sub = *(u8 **)(target + 0x10);
        out_pred[1] = *(f32 *)(tgt_sub + 0x78);
    }

    out_vel[0] = (out_pred[0] - car_x) * inv_dt;
    out_vel[2] = (out_pred[2] - car_z) * inv_dt;
    out_vel[1] = ((out_pred[1] - out_pos[1]) + dt * 2.0115292f * dt) * inv_dt;
    out_vel[3] = 0.0f;

    return (s32)target;
}
