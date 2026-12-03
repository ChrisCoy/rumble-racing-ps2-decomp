/* @orig func_0016A910 0x0016A910 */
#include "ps2types.h"

/*
 * func_0016A910
 *
 * Matrix transformation, collision / rendering setup, and node traversal.
 * Transforms positions with VU0 matrix, initializes hardware/DMA registers,
 * and iterates over hierarchical model/mesh nodes to issue draw and transform commands.
 */

/* External functions */
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_ref(u32, s32);
extern void gs_ot_add_copy(u32, s32);
extern s32  frustum_test_sphere(f32 *pos, void *boxData, u32 axisIndex, f32 radius);
extern void render_flush_dirty_state(void);
extern void camera_store_model_matrix(void *, void *);
extern void camera_update_view_matrix(void *);
extern void camera_update_mvp_matrix(void *);
extern void camera_apply_model_matrix(void *);
extern void render_apply_lighting(f32, void *, void *, void *, s32);

/* Global structures / pointers */

u32 render_draw_o3d_mesh(void *param_1, void *param_2, void *param_3)
{
    u8 stack_buf[16];
    u32 *gp_obj;
    f32 f20;
    u32 result;
    s32 cond_s2;
    u8 cVar;
    u32 scratch_val;
    s32 outer_count;
    void *outer_node;
    s32 i, j;

    gp_obj = (u32 *)GP32(-0x7b50);
    
    /* Zero out 64-bit fields at offsets 0x600, 0x330, and 0x330+0xc0 (0x3f0) */
    *(u64 *)((u8 *)gp_obj + 0x600) = 0;
    *(u64 *)((u8 *)gp_obj + 0x330) = 0;
    *(u64 *)((u8 *)gp_obj + 0x3f0) = 0;

    camera_store_model_matrix(param_2, param_3);
    camera_update_view_matrix(param_2);

    f20 = *(f32 *)((u8 *)param_1 + 0x60);

    /* VU0 transformation of param_1->pos (offset 0x50) by param_2 matrix (offset 0x40) */
    ps2_vmul_mat4x4_v4((f32 *)stack_buf, (const f32 *)((const u8 *)param_2 + 0x40), (const f32 *)((const u8 *)param_1 + 0x50));

    cVar = (u8)frustum_test_sphere((f32 *)stack_buf, param_2, 0, f20);

    if (cVar == 1) {
        return 0;
    }

    cond_s2 = 0;
    if (cVar == 2) {
        cVar = (u8)frustum_test_sphere((f32 *)stack_buf, param_2, 2, f20);
        if (cVar == 2) {
            cond_s2 = 1;
        }
    } else if (cVar == 3) {
        cond_s2 = 1;
    }

    if (cond_s2 == 0) {
        camera_update_mvp_matrix(param_2);
        result = 1;
    } else {
        camera_apply_model_matrix(param_2);
        result = 0;

        if ((u8 *)param_2 + 0xc0 == NULL) {
            gp_obj[0x28] = 0x3f800000;
            gp_obj[0x29] = 0;
            gp_obj[0x2a] = 0;
            gp_obj[0x2b] = 0;
            gp_obj[0x2c] = 0;
            gp_obj[0x2d] = 0x3f800000;
            gp_obj[0x2e] = 0;
            gp_obj[0x2f] = 0;
            gp_obj[0x30] = 0;
            gp_obj[0x31] = 0;
            gp_obj[0x32] = 0x3f800000;
            gp_obj[0x33] = 0;
            gp_obj[0x34] = 0;
            gp_obj[0x35] = 0;
            gp_obj[0x36] = 0;
            gp_obj[0x37] = 0x3f800000;
        } else {
            u32 *src = (u32 *)((u8 *)param_2 + 0xc0);
            for (i = 0; i < 16; i++) {
                gp_obj[0x28 + i] = src[i];
            }
        }

        *(u64 *)((u8 *)gp_obj + 0x600) |= 4;
        if (*((u8 *)gp_obj + 0xe0) != 1) {
            *((u8 *)gp_obj + 0xe0) = 1;
            *(u64 *)((u8 *)gp_obj + 0x600) |= 4;
        }
    }

    render_apply_lighting(0.0f, param_2, param_3, (void *)(ps2_gp + 0xca0), 0);

    if (param_2 == NULL) {
        gp_obj[0] = 0x3f800000;
        gp_obj[1] = 0;
        gp_obj[2] = 0;
        gp_obj[3] = 0;
        gp_obj[4] = 0;
        gp_obj[5] = 0x3f800000;
        gp_obj[6] = 0;
        gp_obj[7] = 0;
        gp_obj[8] = 0;
        gp_obj[9] = 0;
        gp_obj[10] = 0x3f800000;
        gp_obj[11] = 0;
        gp_obj[12] = 0;
        gp_obj[13] = 0;
        gp_obj[14] = 0;
        gp_obj[15] = 0x3f800000;
    } else {
        u32 *src = (u32 *)param_2;
        for (i = 0; i < 16; i++) {
            gp_obj[i] = src[i];
        }
    }

    *(u64 *)((u8 *)gp_obj + 0x600) |= 1;
    if (*((u8 *)gp_obj + 0x40) != 1) {
        *((u8 *)gp_obj + 0x40) = 1;
        *(u64 *)((u8 *)gp_obj + 0x600) |= 1;
    }

    *(u64 *)((u8 *)gp_obj + 0x280) = 0x5000000064ULL;
    *(u64 *)((u8 *)gp_obj + 0x330) |= 0x40000;
    *(u64 *)((u8 *)gp_obj + 0x340) = 0x5000000064ULL;
    *(u64 *)((u8 *)gp_obj + 0x3f0) |= 0x40000;

    {
        s32 val_5b4 = *(s32 *)((u8 *)param_2 + 0x5b4);
        f32 val_5b8 = *(f32 *)((u8 *)param_2 + 0x5b8);
        s32 cvt1 = (s32)(val_5b8 * 16.0f);
        u64 packed1 = ((u64)cvt1 << 32) | (((u64)val_5b4 << 19) | 0xc | 0x160);
        *(u64 *)((u8 *)gp_obj + 0x320) = packed1;
        *(u64 *)((u8 *)gp_obj + 0x330) |= 0x4000;

        s32 cvt2 = (s32)(val_5b8 * 16.0f);
        u64 packed2 = ((u64)cvt2 << 32) | (((u64)val_5b4 << 19) | 0x160);
        *(u64 *)((u8 *)gp_obj + 0x3e0) = packed2;
        *(u64 *)((u8 *)gp_obj + 0x3f0) |= 0x4000;
    }

    *(u32 *)0x700007F0 = 0;
    {
        u32 save_610 = gp_obj[0x184];
        u32 save_574 = gp_obj[0x15d];
        u32 save_608 = gp_obj[0x182];
        u32 save_60c = gp_obj[0x183];

        gp_obj[0x184] = 0;
        gp_obj[0x15d] = 0x70000000;
        gp_obj[0x182] = *(u32 *)0x700007F0;
        gp_obj[0x183] = 0x7f;

        render_flush_dirty_state();

        scratch_val = gp_obj[0x182];
        gp_obj[0x184] = save_610;
        gp_obj[0x15d] = save_574;
        gp_obj[0x182] = save_608;
        gp_obj[0x183] = save_60c;
        *(u32 *)0x700007F0 = scratch_val;
    }

    gp_obj[0x163] = result;
    *(u64 *)((u8 *)gp_obj + 0x600) |= 0x200;

    /* Matrix param_2 + 0x40..0x70 used in node loop below */

    {
        void *p1_10 = *(void **)((u8 *)param_1 + 0x10);
        outer_count = (s32)**(s16 **)((u8 *)p1_10 + 0x10);
        outer_node = **(void ***)((u8 *)p1_10 + 0x18);

        if (**(s16 **)((u8 *)outer_node + 0x10) == 0) {
            outer_count = 1;
            outer_node = p1_10;
        }

        for (i = 0; i < outer_count; i++) {
            s16 inner_count = **(s16 **)((u8 *)outer_node + 0x10);
            void *inner_node = **(void ***)((u8 *)outer_node + 0x18);

            for (j = 0; j < inner_count; j++) {
                void *sub_data = *(void **)((u8 *)inner_node + 0x10);
                if ((*(u8 *)((u8 *)sub_data + 0x5f) & 0x10) == 0) {
                    ps2_vmul_mat4x4_v4((f32 *)stack_buf, (const f32 *)((const u8 *)param_2 + 0x40), (const f32 *)inner_node);

                    gs_ot_select_layer(*(s8 *)((u8 *)sub_data + 0x5e));
                    gs_ot_set_mode(0, *(f32 *)(stack_buf + 8) + *(f32 *)((u8 *)sub_data + 0x58));
                }

                if (*(u32 *)0x700007F0 != 0) {
                    gs_ot_add_copy(0x70000000, *(s32 *)(0x70000000 + 0x7F0));
                }

                gp_obj[0x162] = (s32)*(s16 *)((u8 *)sub_data + 0x5c);
                *(u64 *)((u8 *)gp_obj + 0x600) |= 0x100;
                *(u64 *)((u8 *)gp_obj + 0x600) |= 0x80000000ULL;

                render_flush_dirty_state();

                if (gp_obj[0x182] != 0) {
                    gs_ot_add_copy(gp_obj[0x15d], (s32)gp_obj[0x182]);
                    gp_obj[0x184] += gp_obj[0x182];
                    gp_obj[0x15d] = gp_obj[0x15c] + gp_obj[0x185] * 160000 + gp_obj[0x184] * 0x10;
                    gp_obj[0x182] = 0;
                }

                if (*(u32 *)((u8 *)sub_data + 4) != 0) {
                    gs_ot_add_ref(*(u32 *)((u8 *)inner_node + 0x28), *(s32 *)((u8 *)sub_data + 4) >> 2);
                }

                inner_node = *(void **)((u8 *)inner_node + 0x24);
            }

            outer_node = *(void **)((u8 *)outer_node + 0x24);
        }
    }

    return 1;
}
