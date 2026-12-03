/* @orig func_0017E200 0x0017E200 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *phys_prop_get_preset(s32 id);
extern void *phys_obj_create(void *params);

/*
 * Struct passed on the stack to func_0014A630 at 0x30($sp).
 * Total size appears to be 0x5C bytes (from 0x30 to 0x8C).
 */
struct SpawnParams {
    void *ptr_10;       /* 0x30: param_1 + 0x10 */
    u32 field_80;       /* 0x34: *(param_1 + 0x80) */
    void *ptr_b4;       /* 0x38: param_1 + 0xb4 */
    u32 pad_3c;         /* 0x3c */
    u128 quad_40;       /* 0x40: quadword copy from param_1 + 0x40 */
    u8 byte_50;         /* 0x50: *(u8 *)(obj + 4) */
    u8 pad_51[15];      /* 0x51 */
    f32 vec_60[3];      /* 0x60, 0x64, 0x68: 1.0f, 1.0f, 1.0f */
    u32 zero_6c;        /* 0x6c: 0 */
    f32 calc_70;        /* 0x70: float calculation result */
    f32 f_74;           /* 0x74: *(f32 *)(obj + 8) */
    f32 f_78;           /* 0x78: *(f32 *)(obj + 0xc) */
    f32 f_7c;           /* 0x7c: *(f32 *)(obj + 0x10) */
    f32 f_80;           /* 0x80: *(f32 *)(param_1 + 0x1b4) */
    u32 zero_84;        /* 0x84: 0 */
    u32 zero_88;        /* 0x88: 0 */
};

/*
 * func_0017E200:
 * Looks up an object definition via func_0014AFA0(8), constructs a parameter
 * block on the stack using fields from param_1 and the definition object,
 * invokes func_0014A630 to instantiate/spawn an entity, and sets up cross-references.
 */
void actor_traffic_spawn_body(u8 *param_1)
{
    u8 *obj;
    u8 *spawned;
    struct SpawnParams params;

    obj = (u8 *)phys_prop_get_preset(8);
    if (obj == NULL) {
        return;
    }

    params.ptr_10 = param_1 + 0x10;
    params.field_80 = *(u32 *)(param_1 + 0x80);
    params.ptr_b4 = param_1 + 0xb4;

    /* Quadword copy (lq / sq) from param_1 + 0x40 to sp + 0x40 */
    *(u128 *)&params.quad_40 = *(u128 *)(param_1 + 0x40);

    params.byte_50 = *(u8 *)(obj + 4);
    params.vec_60[0] = 1.0f;
    params.vec_60[1] = 1.0f;
    params.vec_60[2] = 1.0f;
    params.zero_6c = 0;

    params.f_74 = *(f32 *)(obj + 8);
    params.f_78 = *(f32 *)(obj + 0xc);
    params.f_7c = *(f32 *)(obj + 0x10);
    params.f_80 = *(f32 *)(param_1 + 0x1b4);

    /*
     * 0x408e5604 = 4.448f
     * 0x4351f852 = 209.97f
     * 0x3a800000 = 0.0009765625f (1.0f / 1024.0f)
     * 0x4000bce5 = 2.0115292f
     */
    params.calc_70 = (4.448f * *(f32 *)(obj + 0x18) * 209.97f * 0.0009765625f) / 2.0115292f;

    params.zero_84 = 0;
    params.zero_88 = 0;

    spawned = (u8 *)phys_obj_create(&params);
    if (spawned != NULL) {
        *(u8 **)(param_1 + 0xa8) = spawned;
        *(u8 **)(spawned + 0x40) = param_1;

        if (*(u32 *)obj & 0x40) {
            u8 *sub = *(u8 **)(spawned + 0xc);
            *(u32 *)(sub + 0x144) |= 1;
        }
    }
}
