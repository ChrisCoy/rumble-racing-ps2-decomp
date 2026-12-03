/* @orig func_001CD260 0x001CD260 */
#include "ps2types.h"

/*
 * func_001CD260:
 * Initializes and allocates an object/structure of size 0x94. Configures parameters,
 * clamps a count field between 1 and 3, populates positional/scale values,
 * and enters a loop to initialize up to count elements using pseudo-random numbers
 * and color/transform calculations.
 */

extern void *heap_alloc(u32 size, u32 arg1, u32 arg2); /* func_00120E60 */
extern s32 fx_spark_emitter_create(void *params); /* func_00173090 */
extern s32 math_rand_next_a(void); /* func_00127ED0 */

typedef struct SourceSubData {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ f32 pos_x;
    /* 0x24 */ f32 pos_y;
    /* 0x28 */ f32 scale_x;
    /* 0x2c */ f32 scale_y;
    /* 0x30 */ f32 scale_z;
} SourceSubData;

typedef struct SourceData {
    /* 0x00 */ u32 flags;
    /* 0x04 */ u32 id;
    /* 0x08 */ SourceSubData *sub;
    /* 0x0c */ s32 count;
    /* 0x10 */ f32 color_r;
    /* 0x14 */ f32 color_g;
    /* 0x18 */ f32 color_b;
    /* 0x1c */ f32 scale;
} SourceData;

typedef struct ChildElement {
    /* 0x00 */ s32 handle;
    /* 0x04 */ f32 rot_x;
    /* 0x08 */ f32 rot_y;
    /* 0x0c */ f32 step_x;
    /* 0x10 */ f32 step_y;
    /* 0x14 */ f32 base_pos;
    /* 0x18 */ f32 delta;
    /* 0x1c */ u32 color;
} ChildElement;

typedef struct TargetObject {
    /* 0x00 */ u32 active;
    /* 0x04 */ u32 flags;
    /* 0x08 */ u32 id;
    /* 0x0c */ f32 scaled_x;
    /* 0x10 */ f32 scaled_y;
    /* 0x14 */ f32 scaled_z;
    /* 0x18 */ f32 offset_pos_x;
    /* 0x1c */ f32 offset_pos_y;
    /* 0x20 */ ChildElement elements[3];
    /* 0x80 */ s32 count;
    /* 0x84 */ f32 scale;
    /* 0x88 */ f32 half_scale;
    /* 0x8c */ f32 triple_scale;
    /* 0x90 */ f32 factor_scale;
} TargetObject;

TargetObject *fx_orbit_create(SourceData *src) {
    TargetObject *obj;
    s32 i;
    u8 spawn_params[0x70] __attribute__((aligned(16)));

    obj = (TargetObject *)heap_alloc(0x94, 2, 0x40);
    if (obj == NULL) {
        return NULL;
    }

    obj->count = src->count;
    if (obj->count < 4) {
        if (obj->count <= 0) {
            obj->count = 1;
        }
    } else {
        obj->count = 3;
    }

    obj->flags = src->flags;
    obj->id = src->id;

    obj->scaled_x = src->sub->scale_x * 1.5f;
    obj->scaled_y = src->sub->scale_y * 1.5f;
    obj->scaled_z = (src->sub->scale_z * 1.5f) / 3.0f;
    obj->offset_pos_x = src->sub->pos_x + (src->sub->scale_z / 4.0f);
    obj->offset_pos_y = src->sub->pos_y - (src->sub->scale_z / 4.0f);

    obj->scale = src->scale;
    obj->half_scale = obj->scale * 0.5f;
    obj->triple_scale = obj->scale * 3.0f;
    obj->factor_scale = obj->scale * 4.28f;

    *(f32 *)&spawn_params[0x10] = obj->scale;
    *(f32 *)&spawn_params[0x14] = obj->half_scale;

    if ((obj->flags & 1) != 0) {
        *(u32 *)&spawn_params[0x24] = 0;
        *(u32 *)&spawn_params[0x28] = 0;
        *(u32 *)&spawn_params[0x2c] = 0;
        *(f32 *)&spawn_params[0x3c] = 0.4f;
        *(u32 *)&spawn_params[0x40] = 0;
    } else {
        *(u32 *)&spawn_params[0x24] = 0;
        *(u32 *)&spawn_params[0x28] = 0x3f000000; /* 0.5f */
        *(u32 *)&spawn_params[0x2c] = 0;
        *(f32 *)&spawn_params[0x3c] = 0.2f;
        *(f32 *)&spawn_params[0x40] = 0.2f;
    }

    *(u32 *)&spawn_params[0x30] = 0;
    *(u32 *)&spawn_params[0x34] = 0;
    *(u32 *)&spawn_params[0x38] = 0;
    *(u32 *)&spawn_params[0x44] = 0;
    *(u32 *)&spawn_params[0x48] = 0x3d000000; /* 0.03125f */
    *(u32 *)&spawn_params[0x4c] = 0;
    *(u32 *)&spawn_params[0x50] = 0;
    *(u32 *)&spawn_params[0x54] = 0;
    *(u32 *)&spawn_params[0x58] = 0;
    *(u32 *)&spawn_params[0x5c] = 0;
    *(u32 *)&spawn_params[0x60] = 0;
    *(u32 *)&spawn_params[0x64] = 0x20;
    *(u32 *)&spawn_params[0x68] = src->id;

    /* sqc2 vf0: first quadword = (0, 0, 0, 1.0) */
    *(u32 *)&spawn_params[0x00] = 0;
    *(u32 *)&spawn_params[0x04] = 0;
    *(u32 *)&spawn_params[0x08] = 0;
    *(f32 *)&spawn_params[0x0c] = 1.0f;
    *(f32 *)&spawn_params[0x18] = src->color_r;
    *(f32 *)&spawn_params[0x1c] = src->color_g;
    *(f32 *)&spawn_params[0x20] = src->color_b;

    for (i = 0; i < obj->count; i++) {
        s32 handle = fx_spark_emitter_create(spawn_params);
        obj->elements[i].handle = handle;
        if (handle == 0) {
            continue;
        }

        {
            u32 rnd1 = (u32)math_rand_next_a();
            u32 bits1 = (rnd1 & 0x007fffff) | 0x3f800000;
            f32 f_rnd1 = *(f32 *)&bits1 - 1.0f;
            obj->elements[i].rot_x = 6.2831855f * f_rnd1;
        }

        {
            u32 rnd2 = (u32)math_rand_next_a();
            u32 bits2 = (rnd2 & 0x007fffff) | 0x3f800000;
            f32 f_rnd2 = *(f32 *)&bits2 - 1.0f;
            obj->elements[i].rot_y = 6.2831855f * f_rnd2;
        }

        if ((math_rand_next_a() & 1) == 0) {
            *(u32 *)&obj->elements[i].step_x = 0x3e0e0ca9;
        } else {
            *(u32 *)&obj->elements[i].step_x = 0xbe0e0ca9;
        }

        if ((math_rand_next_a() & 1) == 0) {
            *(u32 *)&obj->elements[i].step_y = 0x3d8e0ca9;
        } else {
            *(u32 *)&obj->elements[i].step_y = 0xbd8e0ca9;
        }

        obj->elements[i].delta = 0.00833f * (obj->offset_pos_y - obj->offset_pos_x);
        if ((math_rand_next_a() & 1) != 0) {
            obj->elements[i].delta = -obj->elements[i].delta;
        }

        if (i == 2) {
            obj->elements[i].base_pos = obj->offset_pos_y;
        } else if (i == 1) {
            obj->elements[i].base_pos = 0.0f;
        } else if (i == 0) {
            obj->elements[i].base_pos = obj->offset_pos_x;
        } else {
            obj->elements[i].base_pos = obj->offset_pos_y;
        }

        {
            s32 cr = (s32)(*(f32 *)&spawn_params[0x18] * 255.0f);
            s32 cg = (s32)(*(f32 *)&spawn_params[0x1c] * 255.0f);
            s32 cb = (s32)(*(f32 *)&spawn_params[0x20] * 255.0f);

            obj->elements[i].color = 0x7f000000 | (cb << 16) | (cg << 8) | cr;
        }
    }

    obj->active = 0;
    return obj;
}
