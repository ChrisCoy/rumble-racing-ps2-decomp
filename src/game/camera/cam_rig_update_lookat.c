/* @orig func_00157DD0 0x00157DD0 */
#include "ps2types.h"

/* Forward declarations of callees */
extern void math_euler_to_matrix(f32, f32, f32, u8 *);
extern void track_query_ground_fallback(u8 *, u8 *, f32 *, u8 *);
extern void camera_build_lookat_basis(u8 *, u8 *, u8 *);
extern void camera_set_fov(u8 *, s32, f32);
extern f32 camera_scale_fov(f32, f32, f32);
extern f32 track_query_ground(u8 *, void *, u8 *);
extern s32 track_ai_find_nearest_node(void *, s32);

/* Global data / tables */
#define D_000005B8 ((u8 **)(ps2_gp + 0x5b8))
#define D_00001050 (*(u8 **)(ps2_gp + 0x1050))

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct TargetObj {
    u8 *ptr0;              /* 0x00 */
    u8 pad4[0x8];
    f32 val0C;             /* 0x0C */
    f32 val10;             /* 0x10 */
    f32 val14;             /* 0x14 */
    f32 val18;             /* 0x18 */
    f32 val1C;             /* 0x1C */
    u8 pad20[0x10];
    Vec4 vec30;            /* 0x30 */
    s32 index40;           /* 0x40 */
    u8 pad44[0x40];
    u8 *ptr84;             /* 0x84 */
    s32 count88;           /* 0x88 */
    u8 pad8C[0x4];
    Vec4 vec90;            /* 0x90 */
    f32 angleA0;           /* 0xA0 */
    f32 angleA4;           /* 0xA4 */
    f32 rateA8;            /* 0xA8 */
    f32 rateAC;            /* 0xAC */
    f32 stepB0;            /* 0xB0 */
    u8 padB4[0x0C];
    f32 baseC0[4];         /* 0xC0 */
    f32 stepD0;            /* 0xD0 */
    f32 maxD4;             /* 0xD4 */
    f32 curD8;             /* 0xD8 */
    u8 padDC[0x4];
    Vec4 vecE0;            /* 0xE0 */
    Vec4 vecF0;            /* 0xF0 */
    f32 dist100;           /* 0x100 */
    u32 flags104;          /* 0x104 */
} TargetObj;
_Static_assert(__builtin_offsetof(TargetObj, baseC0) == 0xC0, "C0");
_Static_assert(__builtin_offsetof(TargetObj, flags104) == 0x104, "104");

/*
 * func_00157DD0:
 * Updates target positioning, angles, vector interpolations, and collision/targeting checks.
 */
void cam_rig_update_lookat(TargetObj *obj, f32 delta)
{
    f32 curDist;
    f32 targetVal;
    u8 *base;
    u8 *entry;

    if (obj->count88 == 0 || !(obj->curD8 < obj->maxD4)) {
        base = obj->ptr0;
        if (base != NULL) {
            entry = D_000005B8[obj->index40 * 5];
            if (entry != NULL && (obj->flags104 & 1)) {
                if (obj->ptr84 != NULL && (*(u32 *)(obj->ptr84 + 0x64) & 2)) {
                    f32 dx = *(f32 *)(entry + 0x30) - *(f32 *)(base + 0x2F0);
                    f32 dy = *(f32 *)(entry + 0x34) - *(f32 *)(base + 0x2F4);
                    f32 dz = *(f32 *)(entry + 0x38) - *(f32 *)(base + 0x2F8);
                    f32 dw = *(f32 *)(entry + 0x3C) - *(f32 *)(base + 0x2FC);
                    f32 dist = __builtin_sqrtf(dz * dz + dy * dy + dx * dx + dw * dw);

                    targetVal = camera_scale_fov(*(f32 *)(obj->ptr84 + 0x48), obj->dist100, dist);
                    obj->val0C = targetVal;
                    camera_set_fov(obj->ptr0, 1, obj->val0C);
                }
                camera_build_lookat_basis(obj->ptr0 + 0x2F0, entry + 0x30, obj->ptr0 + 0x2C0);
            }
        }
    } else {
        curDist = obj->curD8 + obj->stepD0 * delta;
        obj->curD8 = curDist;
        if (!(curDist <= obj->maxD4)) {
            obj->curD8 = obj->maxD4;
        }

        if ((*(u32 *)(obj->ptr84 + 0x64) & 2) == 0) {
            obj->val0C += obj->stepB0 * delta;
            camera_set_fov(obj->ptr0, 1, obj->val0C);
        } else {
            entry = D_000005B8[obj->index40 * 5];
            base = obj->ptr0;
            {
                f32 dx = *(f32 *)(entry + 0x30) - *(f32 *)(base + 0x2F0);
                f32 dy = *(f32 *)(entry + 0x34) - *(f32 *)(base + 0x2F4);
                f32 dz = *(f32 *)(entry + 0x38) - *(f32 *)(base + 0x2F8);
                f32 dw = *(f32 *)(entry + 0x3C) - *(f32 *)(base + 0x2FC);
                f32 dist = __builtin_sqrtf(dz * dz + dy * dy + dx * dx + dw * dw);

                targetVal = camera_scale_fov(*(f32 *)(obj->ptr84 + 0x48), obj->dist100, dist);
                obj->val0C = targetVal;
                camera_set_fov(obj->ptr0, 1, obj->val0C);
            }
        }

        /* Interpolate position vector */
        obj->vecE0.x = obj->vecF0.x + obj->baseC0[0] * obj->curD8;
        obj->vecE0.y = obj->vecF0.y + obj->baseC0[1] * obj->curD8;
        obj->vecE0.z = obj->vecF0.z + obj->baseC0[2] * obj->curD8;
        obj->vecE0.w = obj->vecF0.w + obj->baseC0[3] * obj->curD8;

        base = obj->ptr0;
        *(Vec4 *)(base + 0x2F0) = obj->vecE0;

        if ((obj->flags104 & 1) == 0) {
            obj->angleA0 += obj->rateA8 * delta;
            obj->angleA4 += obj->rateAC * delta;
            math_euler_to_matrix(obj->angleA0, obj->angleA4, 0.0f, obj->ptr0 + 0x2C0);
            base = obj->ptr0;
        } else {
            entry = D_000005B8[obj->index40 * 5];
            camera_build_lookat_basis(base + 0x2F0, entry + 0x30, base + 0x2C0);
            base = obj->ptr0;
        }

        *(f32 *)(base + 0x5D0) = track_query_ground(base + 0x5BC, base + 0x2F0, base + 0x5C0);
        base = obj->ptr0;
        if (*(s32 *)(base + 0x5BC) == 0) {
            track_query_ground_fallback(base + 0x5BC, base + 0x2F0, (f32 *)(base + 0x5D0), base + 0x5C0);
        }

        if (*(s32 *)(obj->ptr0 + 0x5BC) == 0) {
            s32 res = track_ai_find_nearest_node(&obj->vecE0, 1);
            if (res >= 0) {
                Vec4 stackVec __attribute__((aligned(16)));
                f32 *src = (f32 *)(D_00001050 + res * 32);
                stackVec.x = src[1];
                stackVec.y = src[2];
                stackVec.z = src[3];
                stackVec.w = 1.0f;

                base = obj->ptr0;
                *(f32 *)(base + 0x5D0) = track_query_ground(base + 0x5BC, &stackVec, base + 0x5C0);

                base = obj->ptr0;
                if (*(s32 *)(base + 0x5BC) == 0) {
                    *(f32 *)(base + 0x5D0) = track_query_ground(base + 0x5BC, &obj->vec90, base + 0x5C0);

                    base = obj->ptr0;
                    if (*(s32 *)(base + 0x5BC) == 0) {
                        entry = D_000005B8[obj->index40 * 5];
                        if (entry != NULL) {
                            *(f32 *)(base + 0x5D0) = track_query_ground(base + 0x5BC, entry + 0x30, base + 0x5C0);
                        }
                    }
                }
            }
        }
    }

    obj->val14 = obj->val10;
    obj->val1C = obj->val18;

    /* Clear 16-byte vector at 0x30 */
    obj->vec30.x = 0.0f;
    obj->vec30.y = 0.0f;
    obj->vec30.z = 0.0f;
    obj->vec30.w = 0.0f;

    base = obj->ptr0;
    if (*(u8 **)(base + 0x5D4) != NULL) {
        *(s32 *)(*(u8 **)(base + 0x5D4) + 0xF0) = 0;
    }
}
