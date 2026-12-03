/* @orig func_00157BB0 0x00157BB0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void math_euler_to_matrix(f32, f32, f32, void *);
extern void track_query_ground_fallback(void *, void *, void *, void *);
extern void camera_rebuild(void *);
extern f32 track_query_ground(void *, void *, void *);
extern s32 track_ai_find_nearest_node(void *, s32);

/* Globals resolved at link time */
#define D_001050 ((void *)GP32(0x1050))
#define D_0005B8 ((void **)(ps2_gp + 0x5B8))

/*
 * func_00157BB0
 *
 * Updates vehicle/camera state, performs raycast/collision tests (func_00162670, func_00153E40),
 * calculates distance between target and vehicle position, and updates target status.
 */
void cam_rig_update_free(u8 *param_1)
{
    u8 *p0;

    if (*(u32 *)(param_1 + 0x104) & 0x10000) {
        p0 = *(u8 **)param_1;
        *(u32 *)(p0 + 0x2f0) = *(u32 *)(param_1 + 0xe0);
        *(u32 *)(p0 + 0x2f4) = *(u32 *)(param_1 + 0xe4);
        *(u32 *)(p0 + 0x2f8) = *(u32 *)(param_1 + 0xe8);
        *(u32 *)(p0 + 0x2fc) = *(u32 *)(param_1 + 0xec);

        math_euler_to_matrix(*(f32 *)(param_1 + 0xa0), *(f32 *)(param_1 + 0xa4), 0.0f, p0 + 0x2c0);
        camera_rebuild(p0);

        p0 = *(u8 **)param_1;
        *(f32 *)(p0 + 0x5d0) = track_query_ground(p0 + 0x5bc, p0 + 0x2f0, p0 + 0x5c0);

        p0 = *(u8 **)param_1;
        if (*(s32 *)(p0 + 0x5bc) == 0) {
            track_query_ground_fallback(p0 + 0x5bc, p0 + 0x2f0, p0 + 0x5d0, p0 + 0x5c0);
        }

        p0 = *(u8 **)param_1;
        if (*(s32 *)(p0 + 0x5bc) == 0) {
            s32 lVar = track_ai_find_nearest_node(param_1 + 0xe0, 1);
            if (lVar >= 0) {
                f32 tempVec[4];
                u8 *base = (u8 *)D_001050 + (lVar << 5);

                tempVec[0] = *(f32 *)(base + 4);
                tempVec[1] = *(f32 *)(base + 8);
                tempVec[2] = *(f32 *)(base + 12);
                *(u32 *)&tempVec[3] = 0x3f800000; /* 1.0f */

                *(f32 *)(p0 + 0x5d0) = track_query_ground(p0 + 0x5bc, tempVec, p0 + 0x5c0);

                p0 = *(u8 **)param_1;
                if (*(s32 *)(p0 + 0x5bc) == 0) {
                    *(f32 *)(p0 + 0x5d0) = track_query_ground(p0 + 0x5bc, param_1 + 0x90, p0 + 0x5c0);

                    p0 = *(u8 **)param_1;
                    if (*(s32 *)(p0 + 0x5bc) == 0) {
                        s32 idx = *(s32 *)(param_1 + 0x40);
                        u8 *obj = (u8 *)D_0005B8[idx * 5]; /* idx * 20 bytes: (idx * 5) * 4 bytes */
                        if (obj != NULL) {
                            *(f32 *)(p0 + 0x5d0) = track_query_ground(p0 + 0x5bc, obj + 0x30, p0 + 0x5c0);
                        }
                    }
                }
            }
        }
    }

    u8 *pTarget = *(u8 **)(param_1 + 0x84);
    if (pTarget != NULL && (*(u32 *)(pTarget + 0x64) & 2)) {
        s32 idx = *(s32 *)(param_1 + 0x40);
        u8 *obj = (u8 *)D_0005B8[idx * 5];
        f32 *v1 = (f32 *)(obj + 0x30);
        f32 *v0 = (f32 *)(*(u8 **)param_1 + 0x2f0);

        f32 dx = v1[0] - v0[0];
        f32 dy = v1[1] - v0[1];
        f32 dz = v1[2] - v0[2];
        f32 dw = v1[3] - v0[3];

        f32 distSq = dx * dx + dy * dy + dz * dz + dw * dw;
        *(f32 *)(param_1 + 0x100) = sqrtf(distSq);
    }

    pTarget = *(u8 **)(param_1 + 0x84);
    if (pTarget != NULL) {
        *(u32 *)(param_1 + 0x10) = *(u32 *)(pTarget + 0x4c);
    }
}
