/* @orig func_0013F150 0x0013F150 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void car_mesh_init(void *src, void *dst);
extern void render_obj_init(void *dst, u32 arg1, u32 arg2);
extern void car_mesh_anim_update(f32 f12, void *a0, void *a1);
extern void car_mesh_anim_submit(void);

typedef struct SourceData {
    u8 pad0[4];
    struct SourceDataSub *sub; /* +0x04 */
    u8 pad8[0x74];
    u32 field_7c;              /* +0x7c */
    u8 pad80[8];
    u32 field_88;              /* +0x88 */
    u32 field_8c;              /* +0x8c */
    u32 field_90;              /* +0x90 */
    u8 pad94[12];
    u128 vec_a0;               /* +0xa0 */
    u128 vec_b0;               /* +0xb0 */
} SourceData;

typedef struct SourceDataSub {
    u8 pad0[0x78];
    u32 field_78;              /* +0x78 */
} SourceDataSub;

typedef struct DestData {
    u8 pad0[4];
    void (*func_4)(void);      /* +0x04 */
    void (*func_8)(void);      /* +0x08 */
    u32 field_c;               /* +0x0c */
    u8 pad10[0x5d0];
    u8 part_5e0[0x74];         /* +0x5e0 */
    u32 field_654;             /* +0x654 */
    u8 pad658[0x18];
    u8 part_670[0x90];         /* +0x670 */
    u32 field_700;             /* +0x700 */
    u32 field_704;             /* +0x704 */
    u8 pad708[8];
    u128 vec_710;              /* +0x710 */
    u128 vec_720;              /* +0x720 */
    u32 field_730;             /* +0x730 */
} DestData;

_Static_assert(__builtin_offsetof(SourceData, field_7c) == 0x7c, "7c");
_Static_assert(__builtin_offsetof(SourceData, field_88) == 0x88, "88");
_Static_assert(__builtin_offsetof(SourceData, vec_a0) == 0xa0, "a0");
_Static_assert(__builtin_offsetof(DestData, part_670) == 0x670, "670");
_Static_assert(__builtin_offsetof(DestData, vec_710) == 0x710, "710");
_Static_assert(__builtin_offsetof(DestData, field_730) == 0x730, "730");

/*
 * Initializes and populates state in dst from src using sub-initializers
 * and 128-bit quadword vector copies (sq/lq).
 */
void car_mesh_anim_init(SourceData *src, DestData *dst)
{
    car_mesh_init(src, dst);

    render_obj_init(&dst->part_5e0, src->field_88, src->sub->field_78);
    render_obj_init(&dst->part_670, src->field_90, src->sub->field_78);

    dst->field_654 = src->field_7c;
    dst->field_700 = src->field_88;
    dst->field_704 = src->field_8c;
    dst->field_730 = 0;

    dst->vec_710 = src->vec_a0;
    dst->vec_720 = src->vec_b0;

    dst->func_4 = car_mesh_anim_update;
    dst->func_8 = car_mesh_anim_submit;
    dst->field_c = 0;
}
