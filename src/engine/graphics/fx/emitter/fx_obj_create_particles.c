/* @orig func_001300F0 0x001300F0 */
#include "ps2types.h"

/* Forward declarations of callees */
extern void *heap_alloc(u32 size, u32 align_type, u32 flags); /* func_00120E60 */
extern void  heap_free(void *ptr); /* func_00121230 */
extern s32   util_mem_copy(void *dst, const void *src, u32 len); /* func_00120330 */
extern void  fx_emitter_init_color_ramp(void *ptr); /* func_0012F310 */
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out); /* func_00121780 */
extern f32   track_query_ground(void *a0, const void *a1, void *a2); /* func_00162670 */

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct TargetStruct {
    u32 unk_00;          /* 0x00 */
    u32 type;            /* 0x04 */
    s32 unk_08;          /* 0x08 */
    u32 flags;           /* 0x0C */
    u8  unk_10[0x80];    /* 0x10 */
    f32 unk_90;          /* 0x90 */
    f32 unk_94;          /* 0x94 */
    u32 unk_98;          /* 0x98 */
    u32 unk_9C;          /* 0x9C */
    f32 unk_A0;          /* 0xA0 */
    f32 unk_A4;          /* 0xA4 */
    f32 unk_A8;          /* 0xA8 */
    f32 unk_AC;          /* 0xAC */
    f32 unk_B0;          /* 0xB0 */
    f32 unk_B4;          /* 0xB4 */
    f32 unk_B8;          /* 0xB8 */
    f32 unk_BC;          /* 0xBC */
    f32 unk_C0;          /* 0xC0 */
    f32 unk_C4;          /* 0xC4 */
    f32 unk_C8;          /* 0xC8 */
    f32 unk_CC;          /* 0xCC */
    f32 unk_D0;          /* 0xD0 */
    f32 unk_D4;          /* 0xD4 */
    f32 unk_D8;          /* 0xD8 */
    u8  pad_DC[0x14];    /* 0xDC */
    f32 unk_F0;          /* 0xF0 */
    u8  pad_F4[0xC];     /* 0xF4 */
    u8  unk_100[0xC];    /* 0x100 */
    u32 unk_10C;         /* 0x10C */
    void *unk_110;       /* 0x110 */
    u8  pad_114[0xC];    /* 0x114 */
    u8  unk_120[0x30];   /* 0x120 */
    Vec4 unk_150;        /* 0x150 */
    u8  *ref_obj;        /* 0x160 */
    u32 unk_164;         /* 0x164 */
    u32 unk_168;         /* 0x168 */
    u32 unk_16C;         /* 0x16C */
    u32 unk_170;         /* 0x170 */
    s32 total_items;     /* 0x174 */
    u32 unk_178;         /* 0x178 */
    s32 num_chunks;      /* 0x17C */
    void *unk_180;       /* 0x180 */
    u8  *elem_buffer;    /* 0x184 */
    u8  pad_188[0x8];    /* 0x188 */
} TargetStruct;

typedef struct InitParam {
    u32 type;            /* 0x00 */
    u32 unk_04;          /* 0x04 */
    u32 flags;           /* 0x08 */
    s32 count;           /* 0x0C */
    f32 unk_10;          /* 0x10 */
    u32 unk_14;          /* 0x14 */
    u32 unk_18;          /* 0x18 */
    f32 f_1c;            /* 0x1C */
    f32 f_20;            /* 0x20 */
    f32 f_24;            /* 0x24 */
    f32 unk_28;          /* 0x28 */
    f32 unk_2C;          /* 0x2C */
    f32 unk_30;          /* 0x30 */
    f32 unk_34;          /* 0x34 */
    f32 angle_pitch;     /* 0x38 */
    f32 angle_yaw;       /* 0x3C */
    f32 unk_40;          /* 0x40 */
    f32 unk_44;          /* 0x44 */
    f32 unk_48;          /* 0x48 */
    f32 unk_4C;          /* 0x4C */
    u8  pad_50[0x10];    /* 0x50 */
    Vec4 initial_vec;    /* 0x60 */
    u8  *ref_obj;        /* 0x70 */
    u32 unk_74;          /* 0x74 */
    u32 unk_78;          /* 0x78 */
    u32 unk_7C;          /* 0x7C */
    void *unk_80;        /* 0x80 */
    u8  pad_84[0xC];     /* 0x84 */
    u8  unk_90[0x80];    /* 0x90 */
} InitParam;

/*
 * func_001300F0:
 * Allocates and initializes a complex track/particle/spline system object (0x190 bytes)
 * and its secondary element buffer based on input parameters.
 */
TargetStruct *fx_obj_create_particles(InitParam *init) {
    TargetStruct *obj;
    s32 count;
    s32 chunks;
    s32 stride;
    s32 i;
    Vec4 stack_vec __attribute__((aligned(16)));

    obj = (TargetStruct *)heap_alloc(0x190, 2, 0x40);
    if (obj == NULL) {
        return NULL;
    }

    obj->unk_00 = 0;
    obj->unk_180 = init->unk_80;

    if (obj->unk_180 != NULL) {
        obj->type = 3;
    } else {
        obj->type = init->type;
    }

    obj->unk_08 = init->unk_04;
    util_mem_copy(obj->unk_10, init->unk_90, 0x80);
    if ((*(s32 *)&obj->unk_10[4] & 0x80000000) == 0) {
        fx_emitter_init_color_ramp(obj->unk_10);
    }

    obj->unk_90 = init->unk_10;
    obj->unk_94 = init->unk_10;
    obj->unk_98 = init->unk_14;
    obj->unk_9C = init->unk_18;
    obj->flags = init->flags;
    obj->unk_110 = NULL;

    count = init->count;
    chunks = count >> 5;
    if (count < 0) {
        chunks = (count + 0x1F) >> 5;
    }
    obj->num_chunks = chunks;

    count = init->count;
    {
        s32 rem = count & 0x1F;          /* count % 32 (C semantics) */
        if (count < 0 && rem != 0) {
            rem -= 0x20;
        }
        count = rem;
    }

    if (count != 0) {
        obj->num_chunks++;
    }

    obj->total_items = obj->num_chunks << 5;
    obj->unk_178 = 0;
    obj->unk_170 = 0;

    if (obj->type == 3) {
        stride = 0xC0;
    } else if (obj->type == 2) {
        stride = 0x110;
    } else if (obj->type == 0) {
        stride = 0x80;
    } else {
        stride = 0x80;
    }

    obj->elem_buffer = (u8 *)heap_alloc(obj->total_items * stride, 2, 0x40);
    if (obj->elem_buffer == NULL) {
        heap_free(obj);
        return NULL;
    }

    obj->unk_A0 = init->unk_28;
    obj->unk_A4 = init->unk_2C;
    obj->unk_A8 = init->unk_30;
    obj->unk_AC = init->unk_34;
    obj->unk_B0 = 1.57079637f - init->angle_yaw;
    obj->unk_B4 = 1.57079637f - init->angle_pitch;

    if (obj->type == 3) {
        stride = 0xC0;
    } else if (obj->type == 2) {
        stride = 0x110;
    } else if (obj->type == 0) {
        stride = 0x80;
    } else {
        stride = 0x80;
    }

    for (i = 0; i < obj->total_items; i++) {
        *(u32 *)(obj->elem_buffer + i * stride + 0x34) = 0x04000000;
    }

    obj->ref_obj = init->ref_obj;
    obj->unk_164 = init->unk_74;
    obj->unk_168 = init->unk_78;
    obj->unk_16C = init->unk_7C;

    if (init->ref_obj != NULL) {
        if ((obj->flags & 0x80000) || (obj->flags & 0x40000)) {
            obj->flags |= 0x20000;
        }
    }

    obj->unk_C8 = init->unk_44;
    obj->unk_CC = init->unk_48;
    obj->unk_D0 = init->unk_4C;
    obj->unk_B8 = init->f_1c;
    obj->unk_BC = init->f_20;
    obj->unk_C0 = init->f_24;
    obj->unk_C4 = init->unk_40;

    math_euler_to_matrix(init->f_1c, init->f_20, init->f_24, obj->unk_120);

    obj->unk_150 = init->initial_vec;

    if (obj->ref_obj == NULL) {
        stack_vec = obj->unk_150;
    } else {
        stack_vec = *(Vec4 *)(obj->ref_obj + 0x30);
    }

    obj->unk_F0 = track_query_ground(&obj->unk_110, &stack_vec, obj->unk_100);
    obj->unk_10C = 0;

    if (obj->unk_110 != NULL) {
        if (init->flags & 0x100000) {
            obj->unk_150.y = obj->unk_F0;
        }
        obj->unk_D8 = 0.0625f;
        obj->unk_D4 = 0.0625f;
    } else {
        obj->unk_D8 = 0.0625f;
        obj->unk_D4 = 0.0625f;
    }

    return obj;
}
