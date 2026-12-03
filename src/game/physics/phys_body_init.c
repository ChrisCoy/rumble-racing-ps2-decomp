/* @orig func_00148380 0x00148380 */
#include "ps2types.h"

/*
 * func_00148380
 *
 * Initializes an object / physics / vehicle state struct at a0 using
 * parameter configuration values from a1.
 *
 * Note: The original R5900 disassembly contains several MMI 128-bit operations
 * (sqc2/sq, quadword zeroing / copying, matrix identity setup).
 * In C, these correspond to clearing quadword vectors / matrices (offsets 0x00..0xf0),
 * setting up an identity matrix at 0xa0..0xdf, and configuring scalar floats
 * at offsets 0x110..0x174.
 */

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct Mat4 {
    Vec4 row[4];
} Mat4;

typedef struct ObjectConfig {
    f32 f0;       /* 0x00 */
    f32 f4;       /* 0x04 */
    f32 f8;       /* 0x08 */
    f32 fc;       /* 0x0c */
    f32 f10;      /* 0x10 */
    u32 flags;    /* 0x14 */
    u32 pad18[2]; /* 0x18 */
    Vec4 v20;     /* 0x20 */
} ObjectConfig;

typedef struct ObjectState {
    Vec4 v0;          /* 0x00 */
    Vec4 v10;         /* 0x10 */
    Vec4 v20;         /* 0x20 */
    Vec4 v30;         /* 0x30 */
    Vec4 v40;         /* 0x40 */
    Vec4 v50;         /* 0x50 */
    Vec4 v60;         /* 0x60 */
    Vec4 v70;         /* 0x70 */
    Vec4 v80;         /* 0x80 */
    Vec4 v90;         /* 0x90 */
    Mat4 transform;   /* 0xa0 - 0xdf */
    Vec4 ve0;         /* 0xe0 */
    Vec4 vf0;         /* 0xf0 */
    f32  pad100[4];   /* 0x100 */
    f32  f110;        /* 0x110 */
    f32  f114;        /* 0x114 */
    f32  f118;        /* 0x118 */
    f32  f11c;        /* 0x11c */
    u32  pad120[9];   /* 0x120 */
    u32  flags;       /* 0x144 */
    u32  pad148;      /* 0x148 */
    f32  f14c;        /* 0x14c */
    f32  f150;        /* 0x150 */
    f32  f154;        /* 0x154 */
    f32  f158;        /* 0x158 */
    f32  f15c;        /* 0x15c */
    f32  f160;        /* 0x160 */
    f32  f164;        /* 0x164 */
    f32  f168;        /* 0x168 */
    f32  f16c;        /* 0x16c */
    f32  f170;        /* 0x170 */
    f32  f174;        /* 0x174 */
} ObjectState;

s32 phys_body_init(ObjectState *obj, const ObjectConfig *cfg) {
    u32 flags;
    f32 prod;

    flags = cfg->flags;
    obj->flags = flags;

    /* Zero out vectors */
    obj->v0.x = 0.0f;
    obj->v0.y = 0.0f;
    obj->v0.z = 0.0f;
    obj->v0.w = 0.0f;

    obj->v20 = obj->v10;

    obj->v10.x = 0.0f;
    obj->v10.y = 0.0f;
    obj->v10.z = 0.0f;
    obj->v10.w = 0.0f;

    obj->v40.x = 0.0f;
    obj->v40.y = 0.0f;
    obj->v40.z = 0.0f;
    obj->v40.w = 0.0f;

    if (flags & 0x80000000) {
        obj->v30.x = 0.0f;
        obj->v30.y = 0.0f;
        obj->v30.z = 0.0f;
        obj->v30.w = 0.0f;
        obj->flags &= 0x7fffffff;   /* dsll32 1 / dsrl32 1 */
    }

    obj->v50.x = 0.0f;
    obj->v50.y = 0.0f;
    obj->v50.z = 0.0f;
    obj->v50.w = 0.0f;

    obj->v30.x = 0.0f;
    obj->v30.y = 0.0f;
    obj->v30.z = 0.0f;
    obj->v30.w = 0.0f;

    obj->v80.x = 0.0f;
    obj->v80.y = 0.0f;
    obj->v80.z = 0.0f;
    obj->v80.w = 0.0f;

    obj->v90.x = 0.0f;
    obj->v90.y = 0.0f;
    obj->v90.z = 0.0f;
    obj->v90.w = 0.0f;

    obj->v60.x = 0.0f;
    obj->v60.y = 0.0f;
    obj->v60.z = 0.0f;
    obj->v60.w = 0.0f;

    obj->v70.x = 0.0f;
    obj->v70.y = 0.0f;
    obj->v70.z = 0.0f;
    obj->v70.w = 0.0f;

    /* vf0 (0,0,0,1) or zero vector store to vf0 */
    obj->vf0.x = 0.0f;
    obj->vf0.y = 0.0f;
    obj->vf0.z = 0.0f;
    obj->vf0.w = 1.0f;   /* sqc2 vf0 = (0,0,0,1) */

    obj->f150 = 0.0f;
    obj->f154 = 0.0f;

    obj->ve0 = cfg->v20;
    obj->f16c = 0.0f;

    /* Identity matrix at transform (0xa0) */
    obj->transform.row[0].x = 1.0f;
    obj->transform.row[0].y = 0.0f;
    obj->transform.row[0].z = 0.0f;
    obj->transform.row[0].w = 0.0f;

    obj->transform.row[1].x = 0.0f;
    obj->transform.row[1].y = 1.0f;
    obj->transform.row[1].z = 0.0f;
    obj->transform.row[1].w = 0.0f;

    obj->transform.row[2].x = 0.0f;
    obj->transform.row[2].y = 0.0f;
    obj->transform.row[2].z = 1.0f;
    obj->transform.row[2].w = 0.0f;

    obj->transform.row[3].x = 0.0f;
    obj->transform.row[3].y = 0.0f;
    obj->transform.row[3].z = 0.0f;
    obj->transform.row[3].w = 1.0f;

    obj->f170 = cfg->fc;
    obj->f168 = 0.0f;
    obj->f14c = 4.0f;
    obj->f15c = cfg->f4;
    obj->f164 = cfg->f0;
    obj->f174 = cfg->f10;

    prod = cfg->f0 * cfg->f8;
    obj->f160 = prod;
    obj->f158 = cfg->f8;

    obj->f110 = 0.0f;
    obj->f114 = -prod;
    obj->f118 = 0.0f;
    obj->f11c = 0.0f;

    return 1;
}
