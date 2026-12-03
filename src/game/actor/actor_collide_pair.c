/* @orig func_0016D9D0 0x0016D9D0 */
#include "ps2types.h"

/*
 * Collision / interaction check between two game objects:
 * 1. Checks 2D horizontal distance (XZ plane: 0x50 and 0x58) against sum of radii (0x74).
 * 2. Checks full 3D distance (including Y axis: 0x54, via offset +0x10 and +0x44) against sum of radii.
 * 3. Calls func_0016DAE0() to check detailed collision / conditions.
 * 4. Triggers callbacks at offset 0xac if flag bit 0x00800000 in offset 0xd4 is not set.
 */

extern s32 actor_test_bounds_overlap(void *a, void *b);

void actor_collide_pair(void *objA, void *objB)
{
    f32 dx = *(f32 *)((u8 *)objA + 0x50) - *(f32 *)((u8 *)objB + 0x50);
    f32 dz = *(f32 *)((u8 *)objA + 0x58) - *(f32 *)((u8 *)objB + 0x58);
    f32 dist2D_sq = dx * dx + dz * dz;
    f32 radius_sum = *(f32 *)((u8 *)objA + 0x74) + *(f32 *)((u8 *)objB + 0x74);

    if (__builtin_sqrtf(dist2D_sq) < radius_sum) {
        f32 dy = *(f32 *)((u8 *)objA + 0x10 + 0x44) - *(f32 *)((u8 *)objB + 0x10 + 0x44);
        f32 dist3D_sq = dist2D_sq + dy * dy;

        if (__builtin_sqrtf(dist3D_sq) < radius_sum) {
            if (actor_test_bounds_overlap((u8 *)objA + 0x10, (u8 *)objB + 0x10) != 0) {
                if ((*(u32 *)((u8 *)objB + 0xd4) & 0x00800000) == 0) {
                    void (*callbackA)(s32, void *, void *, s32) = *(void (**)(s32, void *, void *, s32))((u8 *)objA + 0xac);
                    callbackA(8, objA, objB, 0);
                }

                if ((*(u32 *)((u8 *)objA + 0xd4) & 0x00800000) == 0) {
                    void (*callbackB)(s32, void *, void *, s32) = *(void (**)(s32, void *, void *, s32))((u8 *)objB + 0xac);
                    callbackB(8, objB, objA, 1);
                }
            }
        }
    }
}
