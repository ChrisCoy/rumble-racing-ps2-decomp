/* @orig func_00130510 0x00130510 */
#include "ps2types.h"

/*
 * Callee prototypes
 */
extern s32 math_rand_next_a(void);
extern s32 fx_o3d_ring_next(u32 a0);
extern f32 track_query_ground(void *a0, void *a1, void *a2);

/*
 * External data
 */
extern u8 D_001E0420[];
extern f32 *D_001F2044;

/* random float in [0,1): random mantissa bits OR'd into 1.0f (bit pattern, mtc1), minus 1.0 */
static inline f32 rand01(void) {
    union { u32 u; f32 f; } b;
    b.u = ((u32)math_rand_next_a() & 0x7FFFFF) | 0x3F800000;
    return b.f - 1.0f;
}

typedef struct Vector4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vector4;

/*
 * func_00130510:
 * Spawns and initializes an entity/particle instance in the object's ring buffer
 * based on configuration presets and random variations.
 */
void fx_obj_emit_particle(u8 *obj, s32 param_2, Vector4 *param_3, Vector4 *param_4)
{
    Vector4 stackVec;
    u8 *src;
    u8 *dst;
    s32 elem_size;
    s32 obj_type;
    s32 idx;
    f32 rand_val;

    if (obj == NULL) {
        return;
    }

    if (*(s32 *)(obj + 0x178) == 0) {
        u32 flags = *(u32 *)(obj + 0xc);
        if ((flags & 0x00c00000) != 0 || (flags & 0x00020000) != 0) {
            u8 *mat = *(u8 **)(obj + 0x160);
            if (mat != NULL) {
                Vector4 *v_in = (Vector4 *)(obj + 0x150);
                Vector4 *m = (Vector4 *)mat;
                Vector4 *v_out = (Vector4 *)(obj + 0xe0);

                v_out->x = m[0].x * v_in->x + m[1].x * v_in->y + m[2].x * v_in->z + m[3].x * v_in->w;
                v_out->y = m[0].y * v_in->x + m[1].y * v_in->y + m[2].y * v_in->z + m[3].y * v_in->w;
                v_out->z = m[0].z * v_in->x + m[1].z * v_in->y + m[2].z * v_in->z + m[3].z * v_in->w;
                v_out->w = m[0].w * v_in->x + m[1].w * v_in->y + m[2].w * v_in->z + m[3].w * v_in->w;
            } else {
                *(Vector4 *)(obj + 0xe0) = *(Vector4 *)(obj + 0x150);
            }
        } else {
            u8 *v160 = *(u8 **)(obj + 0x160);
            if (v160 != NULL) {
                *(Vector4 *)(obj + 0xe0) = *(Vector4 *)(v160 + 0x30);
            } else {
                *(Vector4 *)(obj + 0xe0) = *(Vector4 *)(obj + 0x150);
            }
        }

        if (*(u8 **)(obj + 0x160) != NULL) {
            stackVec = *(Vector4 *)(*(u8 **)(obj + 0x160) + 0x30);
        } else {
            stackVec = *(Vector4 *)(obj + 0x150);
        }

        if ((*(u32 *)(obj + 0xc) & 0x800) == 0) {
            if (*(void **)(obj + 0x16c) != NULL) {
                *(u32 *)(obj + 0x110) = **(u32 **)(obj + 0x16c);
            } else {
                *(f32 *)(obj + 0xf0) = track_query_ground(obj + 0x110, &stackVec, obj + 0x100);
                *(u32 *)(obj + 0x10c) = 0;
            }
        }

        *(f32 *)(obj + 0xd4) = 0.0625f;
    }

    if ((*(u32 *)(obj + 0xc) & 0x01008000) != 0) {
        return;
    }

    if (param_2 == -1) {
        src = obj + 0x10;
    } else {
        src = D_001E0420 + (param_2 * 0x80);
    }

    if ((*(u32 *)(obj + 0xc) & 0x02000000) == 0) {
        if (*(s32 *)(obj + 0x178) >= *(s32 *)(obj + 0x174)) {
            return;
        }
    } else if (*(s32 *)(obj + 0x178) == *(s32 *)(obj + 0x174)) {
        *(s32 *)(obj + 0x170) += 1;
        if (*(s32 *)(obj + 0x170) >= *(s32 *)(obj + 0x174)) {
            *(s32 *)(obj + 0x170) = 0;
        }
        *(s32 *)(obj + 0x178) -= 1;
    }

    obj_type = *(s32 *)(obj + 4);
    if (obj_type == 3) {
        elem_size = 0xc0;
    } else if (obj_type == 2) {
        elem_size = 0x110;
    } else {
        elem_size = 0x80;
    }

    idx = *(s32 *)(obj + 0x170) + *(s32 *)(obj + 0x178);
    if (idx >= *(s32 *)(obj + 0x174)) {
        idx -= *(s32 *)(obj + 0x174);
    }
    *(s32 *)(obj + 0x178) += 1;

    dst = *(u8 **)(obj + 0x184) + idx * elem_size;

    if ((*(u32 *)(src + 4) & 0x2000) == 0) {
        *(f32 *)(dst + 0x64) = *(f32 *)(src + 0x1c);
    } else {
        rand_val = rand01();
        *(f32 *)(dst + 0x64) = *(f32 *)(src + 0x1c) * (1.0f - rand_val * 2.0f);
    }

    if (param_4 != NULL) {
        *(Vector4 *)(dst + 0x40) = *param_4;
    } else {
        ((Vector4 *)(dst + 0x40))->x = 0.0f;
        ((Vector4 *)(dst + 0x40))->y = 0.0f;
        ((Vector4 *)(dst + 0x40))->z = 0.0f;
        ((Vector4 *)(dst + 0x40))->w = 0.0f;
    }

    if ((*(u32 *)(obj + 0xc) & 0x20000) == 0) {
        *(Vector4 *)(dst + 0x00) = *param_3;
    } else {
        Vector4 *v150 = (Vector4 *)(obj + 0x150);
        ((Vector4 *)(dst + 0x00))->x = param_3->x - v150->x;
        ((Vector4 *)(dst + 0x00))->y = param_3->y - v150->y;
        ((Vector4 *)(dst + 0x00))->z = param_3->z - v150->z;
        ((Vector4 *)(dst + 0x00))->w = 1.0f;
    }

    *(Vector4 *)(dst + 0x20) = *(Vector4 *)(src + 0x30);
    *(f32 *)(dst + 0x38) = *(f32 *)(src + 0x24);
    *(u32 *)(dst + 0x34) = (u32)*(u16 *)(src + 4);
    *(u32 *)(dst + 0x3c) = 0;
    *(u32 *)(dst + 0x54) = *(u32 *)(obj + 0x110);

    if (*(f32 *)(src + 0x14) == 0.0f) {
        *(f32 *)(dst + 0x50) = *(f32 *)(src + 0x10);
    } else {
        rand_val = rand01();
        *(f32 *)(dst + 0x50) = (*(f32 *)(src + 0x10) + *(f32 *)(src + 0x14) * 2.0f * rand_val) - *(f32 *)(src + 0x14);
    }

    *(f32 *)(dst + 0x1c) = *(f32 *)(dst + 0x50) * 0.5f;

    if (*(f32 *)(src + 0x7c) == 0.0f) {
        *(u32 *)(dst + 0x34) |= 0x08000000;
    }
    if (*(f32 *)(src + 0x70) == 0.0f) {
        *(u32 *)(dst + 0x34) |= 0x10000000;
    }
    if (*(f32 *)(src + 0x74) == 0.0f) {
        *(u32 *)(dst + 0x34) |= 0x20000000;
    }
    if (*(f32 *)(src + 0x78) == 0.0f) {
        *(u32 *)(dst + 0x34) |= 0x40000000;
    }

    if ((*(u32 *)(dst + 0x34) & 0x78000000) == 0x78000000) {
        *(u32 *)(src + 4) |= 0x20000000;
    }

    *(s32 *)(dst + 0x30) = param_2;

    if (obj_type == 3) {
        *(s32 *)(dst + 0x80) = fx_o3d_ring_next(*(u32 *)(obj + 0x180));
        *(u32 *)(dst + 0x68) = 0;
        *(u32 *)(dst + 0x64) = 0;
        *(u32 *)(dst + 0x60) = 0;

        rand_val = rand01();
        *(f32 *)(dst + 0x6c) = *(f32 *)(obj + 0xc8) * (1.0f - rand_val * 2.0f);

        rand_val = rand01();
        *(f32 *)(dst + 0x70) = *(f32 *)(obj + 0xcc) * (1.0f - rand_val * 2.0f);

        rand_val = rand01();
        *(f32 *)(dst + 0x74) = *(f32 *)(obj + 0xd0) * (1.0f - rand_val * 2.0f);
    } else if (obj_type == 2) {
        *(u32 *)(dst + 0x68) = 0;
        *(u32 *)(dst + 0x64) = 0;
        *(u32 *)(dst + 0x60) = 0;
        *(f32 *)(dst + 0x6c) = *(f32 *)(obj + 0xc8);
        *(f32 *)(dst + 0x70) = *(f32 *)(obj + 0xcc);
        *(f32 *)(dst + 0x74) = *(f32 *)(obj + 0xd0);
    } else {
        if ((*(u32 *)(dst + 0x34) & 0x800) != 0) {
            rand_val = rand01();
            *(f32 *)(dst + 0x60) = rand_val * 6.2831855f;
        } else {
            *(u32 *)(dst + 0x60) = 0;
        }

        s32 angle_idx = (s32)(*(f32 *)(dst + 0x60) * 2607.5945f);
        *(f32 *)(dst + 0x10) = D_001F2044[angle_idx & 0x3fff];
        *(f32 *)(dst + 0x14) = D_001F2044[(angle_idx + 0x1000) & 0x3fff];
    }

    *(u32 *)(obj + 0xc) |= 0x40000000;
}
