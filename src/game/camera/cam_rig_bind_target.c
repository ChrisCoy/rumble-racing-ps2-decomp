/* @orig func_00158220 0x00158220 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void cam_rig_reset(void *obj, s32 index);

/*
 * External global array / table indexed by (index * 0x30)
 * Metrowerks used gp-relative or table base:
 * 00158220: sll v1, a0, 1; addu v1, v1, a0; sll a0, v1, 4 (a0 * 48 = 0x30)
 * addiu v1, $gp, 0x4f0; addu a0, v1, a0
 * Let D_001F1BE0 be the base structure table.
 */
extern u8 D_001F1BE0[];

/*
 * func_00158220
 *
 * Updates trajectory / target tracking data between an object and its target/waypoint.
 * Computes delta position, distance, normalized direction vector using VU0/COP2 macros,
 * and relative angular deltas wrapped to [-PI, PI], scaled by duration / step size.
 */
void cam_rig_bind_target(s32 index, u8 *target)
{
    u8 *entry = &D_001F1BE0[index * 0x30];
    u8 *obj;
    f32 sum_sq;
    f32 dist;
    f32 delta_rot_x;
    f32 delta_rot_y;
    f32 delta_rot_z;

    *(u32 *)(entry + 0x2C) = 0;
    obj = *(u8 **)(entry + *(u32 *)(entry + 0x2C) * 4);

    *(u8 **)(obj + 0x84) = target;
    *(u8 **)(obj + 0x88) = *(u8 **)(target + 0x54);

    /* Copy 16 bytes from target + 0x10 to obj + 0x90 */
    *(u128 *)(obj + 0x90) = *(u128 *)(*(u8 **)(obj + 0x84) + 0x10);

    /*
     * VU0 / Vector addition:
     * (target + 0x10) + (target + 0x30) -> obj + 0xE0 and obj + 0xF0
     */
    {
        const f32 *src10 = (const f32 *)(*(u8 **)(obj + 0x84) + 0x10);
        const f32 *src30 = (const f32 *)(*(u8 **)(obj + 0x84) + 0x30);
        f32 *dstE0 = (f32 *)(obj + 0xE0);
        f32 *dstF0 = (f32 *)(obj + 0xF0);
        for (int k = 0; k < 4; k++) {
            f32 sum = src10[k] + src30[k];
            dstE0[k] = sum;
            dstF0[k] = sum;
        }
    }

    *(f32 *)(obj + 0xA0) = *(f32 *)(*(u8 **)(obj + 0x84) + 0x40);
    *(f32 *)(obj + 0xA4) = *(f32 *)(*(u8 **)(obj + 0x84) + 0x44);

    *(u32 *)(obj + 0x104) = (*(u32 *)(obj + 0x104) & 0xFFFF0000) | *(u16 *)(target + 0x64);

    *(f32 *)(obj + 0x0C) = *(f32 *)(target + 0x48);
    *(f32 *)(obj + 0x10) = *(f32 *)(target + 0x4C);

    if (*(u8 **)(obj + 0x88) != NULL) {
        u8 *next = *(u8 **)(obj + 0x88);

        /*
         * Compute next pos = (next + 0x10) + (next + 0x30)
         * delta = next pos - (obj + 0xE0) -> obj + 0xC0
         */
        {
            const f32 *n10 = (const f32 *)(next + 0x10);
            const f32 *n30 = (const f32 *)(next + 0x30);
            const f32 *curE0 = (const f32 *)(obj + 0xE0);
            f32 *dstC0 = (f32 *)(obj + 0xC0);
            for (int k = 0; k < 4; k++) {
                dstC0[k] = (n10[k] + n30[k]) - curE0[k];
            }
        }

        /* original sums z2 + (x2 + y2), then + w2 */
        sum_sq = *(f32 *)(obj + 0xC8) * *(f32 *)(obj + 0xC8)
               + (*(f32 *)(obj + 0xC0) * *(f32 *)(obj + 0xC0)
               + *(f32 *)(obj + 0xC4) * *(f32 *)(obj + 0xC4))
               + *(f32 *)(obj + 0xCC) * *(f32 *)(obj + 0xCC);

        dist = __builtin_sqrtf(sum_sq);
        *(f32 *)(obj + 0xD4) = dist;

        if (dist > 0.00000100000005f) {
            f32 inv_dist = 1.0f / *(f32 *)(obj + 0xD4);
            f32 *c0 = (f32 *)(obj + 0xC0);
            for (int k = 0; k < 4; k++) {
                c0[k] *= inv_dist;
            }
        }

        *(f32 *)(obj + 0xD0) = *(f32 *)(obj + 0xD4) / *(f32 *)(target + 0x58);
        *(u32 *)(obj + 0xD8) = 0;

        delta_rot_x = *(f32 *)(*(u8 **)(obj + 0x88) + 0x40) - *(f32 *)(*(u8 **)(obj + 0x84) + 0x40);
        *(f32 *)(obj + 0xA8) = delta_rot_x;
        if (delta_rot_x > 3.14159274f) {
            *(f32 *)(obj + 0xA8) -= 6.28318548f;
        } else if (*(f32 *)(obj + 0xA8) < -3.14159274f) {
            *(f32 *)(obj + 0xA8) += 6.28318548f;
        }
        *(f32 *)(obj + 0xA8) /= *(f32 *)(*(u8 **)(obj + 0x84) + 0x58);

        delta_rot_y = *(f32 *)(*(u8 **)(obj + 0x88) + 0x44) - *(f32 *)(*(u8 **)(obj + 0x84) + 0x44);
        *(f32 *)(obj + 0xAC) = delta_rot_y;
        if (delta_rot_y > 3.14159274f) {
            *(f32 *)(obj + 0xAC) -= 6.28318548f;
        } else if (*(f32 *)(obj + 0xA8) < -3.14159274f) {
            *(f32 *)(obj + 0xAC) += 6.28318548f;
        }
        *(f32 *)(obj + 0xAC) /= *(f32 *)(*(u8 **)(obj + 0x84) + 0x58);

        delta_rot_z = *(f32 *)(*(u8 **)(obj + 0x88) + 0x48) - *(f32 *)(*(u8 **)(obj + 0x84) + 0x48);
        *(f32 *)(obj + 0xB0) = delta_rot_z / *(f32 *)(*(u8 **)(obj + 0x84) + 0x58);
    }

    cam_rig_reset(obj, index);
}
