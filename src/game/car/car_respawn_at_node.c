/* @orig func_001361F0 0x001361F0 */
#include "ps2types.h"

/* Unknown callees */
extern void track_ai_get_node_frame(s32 a0, void *destPos, void *destMat);  /* original also zeroes $a3, callee ignores it */
extern void car_update_wheel_transforms(void *obj);
extern void car_sample_wheel_ground(void *obj);
extern void car_powerup_reset_all(void *a0);
extern void skidmark_mark_reset(void *obj);

extern u32 D_001F0F50;


typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct Matrix4x4 {
    Vector4 row[4];
} Matrix4x4;

typedef struct ObjSub {
    Vector4 v0;         /* 0x00 */
    Vector4 v10;        /* 0x10 */
    Vector4 v20;        /* 0x20 */
    Vector4 v30;        /* 0x30 */
    Vector4 v40;        /* 0x40 */
    u8 pad50[0x10];
    Vector4 v60;        /* 0x60 */
    u8 pad70[0x10];
    Vector4 v80;        /* 0x80 */
    u8 pad90[0x10];
    Matrix4x4 matA0;    /* 0xa0: 4 rows of Vector4 -> a0, b0, c0, d0 */
    Vector4 vE0;        /* 0xe0 */
    Vector4 vF0;        /* 0xf0 */
    Vector4 v100;       /* 0x100 */
    u8 pad110[0x34];
    u32 flags144;       /* 0x144 */
} ObjSub;

typedef struct ObjCallback {
    u32 dummy;
    void (*fn)(f32, void *, void *);
} ObjCallback;

typedef struct TargetObj {
    u8 pad00[0x0c];
    ObjSub *sub;            /* 0x0c */
    void *target10;         /* 0x10 */
    ObjCallback *cb14;      /* 0x14 */
    u8 pad18[0x04];
    u32 flags1C;           /* 0x1c */
    u8 pad20[0x8d4];
    void *entries8F4[4];   /* 0x8f4 */
    u8 pad904[0xf0];
    u32 flags9F4;          /* 0x9f4 */
    u8 pad9F8[0x10];
    void *fieldA08;        /* 0xa08 */
    u8 padA0C[0x10];
    u32 fieldA1C;          /* 0xa1c */
    u32 fieldA20;          /* 0xa20 */
    u32 fieldA24;          /* 0xa24 */
    u32 fieldA28;          /* 0xa28 */
    u8 padA2C[0x34];
    Matrix4x4 matA60;      /* 0xa60 */
    u8 padAA0[0x3c];
    u8 fieldADC;           /* 0xadc */
    u8 padADD[0x03];
    u32 fieldAE0;          /* 0xae0 */
    u8 padAE4[0x1c];
    u32 fieldB00;          /* 0xb00 */
} TargetObj;

/*
 * func_001361F0:
 * Updates object transforms and state flags, computes transformed offset vector
 * via VU0/COP2 matrix-vector multiply, invokes callbacks, and cleans up active sub-objects.
 */
void car_respawn_at_node(TargetObj *obj) {
    ObjSub *sub = obj->sub;
    s32 i;
    Vector4 tempV;
    Vector4 posSum;

    track_ai_get_node_frame((s32)&sub->matA0.row[3], &sub->matA0.row[3], &sub->matA0.row[0]);

    sub->matA0.row[3].y += 0.625f;

    sub->v0.x = 0.0f;
    sub->v0.y = 0.0f;
    sub->v0.z = 0.0f;
    sub->v0.w = 0.0f;

    sub->v20 = sub->v10;

    sub->v10.x = 0.0f;
    sub->v10.y = 0.0f;
    sub->v10.z = 0.0f;
    sub->v10.w = 0.0f;

    sub->v40.x = 0.0f;
    sub->v40.y = 0.0f;
    sub->v40.z = 0.0f;
    sub->v40.w = 0.0f;

    if (sub->flags144 & 0x80000000) {
        sub->v30.x = 0.0f;
        sub->v30.y = 0.0f;
        sub->v30.z = 0.0f;
        sub->v30.w = 0.0f;
        sub->flags144 = (u32)(((u64)(s64)(s32)sub->flags144 << 33) >> 33);
    }

    sub->v80.x = 0.0f;
    sub->v80.y = 0.0f;
    sub->v80.z = 0.0f;
    sub->v80.w = 0.0f;

    sub->v60.x = 0.0f;
    sub->v60.y = 0.0f;
    sub->v60.z = 0.0f;
    sub->v60.w = 0.0f;

    obj->fieldA28 = 0;
    obj->flags1C &= ~0x00100000;
    sub->flags144 &= ~0x40000000;
    obj->flags1C |= 0x00040000;

    D_001F0F50 = 0;

    obj->matA60 = sub->matA0;

    obj->cb14->fn(0.0f, obj, obj->cb14);
    sub = obj->sub;   /* asm reloads obj->sub after every call */

    posSum.x = sub->vE0.x + sub->vF0.x;
    posSum.y = sub->vE0.y + sub->vF0.y;
    posSum.z = sub->vE0.z + sub->vF0.z;
    posSum.w = 1.0f;

    tempV.x = sub->matA0.row[0].x * posSum.x + sub->matA0.row[1].x * posSum.y + sub->matA0.row[2].x * posSum.z + sub->matA0.row[3].x * posSum.w;
    tempV.y = sub->matA0.row[0].y * posSum.x + sub->matA0.row[1].y * posSum.y + sub->matA0.row[2].y * posSum.z + sub->matA0.row[3].y * posSum.w;
    tempV.z = sub->matA0.row[0].z * posSum.x + sub->matA0.row[1].z * posSum.y + sub->matA0.row[2].z * posSum.z + sub->matA0.row[3].z * posSum.w;
    tempV.w = sub->matA0.row[0].w * posSum.x + sub->matA0.row[1].w * posSum.y + sub->matA0.row[2].w * posSum.z + sub->matA0.row[3].w * posSum.w;

    sub->v100 = tempV;

    car_update_wheel_transforms(obj);
    car_sample_wheel_ground(obj);
    car_powerup_reset_all(obj->fieldA08);

    for (i = 0; i < 4; i++) {
        if (obj->entries8F4[i] != NULL) {
            skidmark_mark_reset(obj->entries8F4[i]);
        }
    }

    obj->fieldAE0 = 0;
    obj->fieldADC = 0;
    obj->flags9F4 &= ~0x800;
    obj->fieldB00 = 0;
    obj->fieldA1C = 0;
    obj->fieldA20 = 0;
    obj->fieldA24 = 0;

    sub = obj->sub;
    *(Vector4 *)((u8 *)obj->target10 + 0x130) = sub->matA0.row[3];
}
