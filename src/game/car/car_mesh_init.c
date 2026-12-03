/* @orig func_0013E420 0x0013E420 */
#include "ps2types.h"

/* Forward declaration / target definition first */
void car_mesh_init(u32 *param_1, u32 *param_2);

/* Known callees */
extern struct Node *res_find(s32 key1, s32 key2); /* func_00127C90 */

/* Unknown callees */
extern void car_mesh_apply_wheel_offset(void *obj, f32 delta);   /* must match the definition's int/float args */
extern void render_obj_init(void *arg0, u32 arg1, u32 arg2); /* func_00168230 */
extern void car_mesh_update_base(f32 f12, u8 *a0, u8 *a1); /* func_0013DD00 */
extern void car_mesh_submit_base(u8 *obj, s32 param_2); /* func_0013DBE0 */

/*
 * func_0013E420:
 * Initializes and copies data from an input structure (param_1) into a target
 * structure (param_2). Performs various sub-object initializations via func_00168230,
 * queries a node with key (0x6F336420, 0x1772) if flags match, computes normalized
 * scale/ratio float parameters, sets function pointers, and copies final fields.
 */
void car_mesh_init(u32 *param_1, u32 *param_2)
{
    u32 *obj_4;
    u32 common_7c;
    u32 ref_78;
    struct Node *node;
    u8 *node_data;
    f32 diff;
    f32 denom;
    f32 scale;
    u32 i;

    /* Copy initial fields */
    param_2[0x175] = param_1[0x21]; /* 0x5D4 */
    obj_4 = (u32 *)param_1[1];
    param_2[0] = (u32)obj_4;
    common_7c = param_1[0x1F];      /* 0x7C */
    obj_4[0x74 / 4] = common_7c;

    param_2[0x170] = param_1[0x1B]; /* 0x5C0 */
    param_2[0x171] = param_1[0x1C]; /* 0x5C4 */
    param_2[0x172] = param_1[0x1D]; /* 0x5C8 */
    param_2[0x173] = param_1[0x1E]; /* 0x5CC */

    /* Copy 16 words (0x40 bytes) from param_1 + 4 to param_2 + 4 */
    for (i = 0; i < 16; i++) {
        param_2[4 + i] = param_1[4 + i];
    }

    car_mesh_apply_wheel_offset(param_2, 0.0f);

    ref_78 = obj_4[0x78 / 4];

    /* Sub-initializations with 0x5C0 */
    render_obj_init((u8 *)param_2 + 0x410, param_2[0x170], ref_78);
    render_obj_init((u8 *)param_2 + 0x380, param_2[0x170], ref_78);

    /* Sub-initializations with 0x5C4 */
    render_obj_init((u8 *)param_2 + 0x4A0, param_2[0x171], ref_78);
    render_obj_init((u8 *)param_2 + 0x530, param_2[0x171], ref_78);

    param_2[0x121] = common_7c; /* 0x484 */
    param_2[0x0FD] = common_7c; /* 0x3F4 */
    param_2[0x145] = common_7c; /* 0x514 */
    param_2[0x169] = common_7c; /* 0x5A4 */

    /* Sub-initializations with fields from param_1 */
    render_obj_init((u8 *)param_2 + 0x140, param_1[0x19], ref_78);
    render_obj_init((u8 *)param_2 + 0x0B0, param_1[0x18], ref_78);
    render_obj_init((u8 *)param_2 + 0x1D0, param_1[0x1A], ref_78);

    param_2[0x06D] = common_7c; /* 0x1B4 */
    param_2[0x049] = common_7c; /* 0x124 */
    param_2[0x091] = common_7c; /* 0x244 */

    if ((param_1[0] & 3) != 0) {
        node = res_find(0x6F336420, 0x1772);
        if (node != 0) {
            node_data = *(u8 **)node;        /* lw $a1,0($s2): the node's first word */
            render_obj_init((u8 *)param_2 + 0x260, (u32)node_data, ref_78);

            if ((param_1[0] & 2) != 0) {
                render_obj_init((u8 *)param_2 + 0x2F0, (u32)node_data, ref_78);
            } else {
                render_obj_init((u8 *)param_2 + 0x2F0, 0, ref_78);
            }

            diff = *(f32 *)((u8 *)param_1 + 0x30) - *(f32 *)((u8 *)param_1 + 0x40);
            denom = 2.0f * *(f32 *)(*(u8 **)((u8 *)param_2 + 0x2D0) + 0x40);
            scale = __builtin_fabsf(diff) / denom;

            *(f32 *)((u8 *)param_2 + 0x0A0) = scale;
            *(f32 *)((u8 *)param_2 + 0x0A4) = scale;
            *(f32 *)((u8 *)param_2 + 0x0A8) = scale;
        } else {
            render_obj_init((u8 *)param_2 + 0x260, 0, ref_78);
            render_obj_init((u8 *)param_2 + 0x2F0, 0, ref_78);
        }
        param_2[0x0B5] = common_7c; /* 0x2D4 */
        param_2[0x0D9] = common_7c; /* 0x364 */
    } else {
        render_obj_init((u8 *)param_2 + 0x260, 0, ref_78);
        render_obj_init((u8 *)param_2 + 0x2F0, 0, ref_78);
    }

    /* Copy 4 words (0x10 bytes) from param_1 + 0x50 to param_2 + 0x90 */
    for (i = 0; i < 4; i++) {
        param_2[0x24 + i] = param_1[0x14 + i];
    }

    /* Set function pointers and callbacks */
    param_2[1] = (u32)car_mesh_update_base;
    param_2[2] = (u32)car_mesh_submit_base;
    param_2[3] = 0;
    param_2[0x174] = param_1[0x20]; /* 0x5D0 */
}
