/* @orig func_0016F6C0 0x0016F6C0 */
#include "ps2types.h"

/* Unknown callees */
extern void gs_ot_select_layer(s8); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8, f32); /* func_0012C270 */
extern void gs_ot_add_ref(u32 src, u32 qwc); /* func_0012C290 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void camera_set_model_matrix(void *obj, void *mtx); /* naked EABI callee: reads $a0 and $a1 (NULL = skip) */
extern void scene_vis_submit_sector(void *, u32); /* func_0016E1B0 */

/* Global pointer reference */
extern u8 *g_render_state; /* D_001E9BA0 */

/* $s0/$s1 are used as in the original (arg1 then the list pointer / the outer index): 0012C340 saves $s0 where 00168580
 * later copies it uninitialised, and so are the caller's $s0/$s1 that this function saves at sp+0x00 / sp+0x10. */
register u8 *r_s0 __asm__("$16");
register s32 r_s1 __asm__("$17");

/*
 * func_0016F6C0
 *
 * Iterates through render/display lists, configuring hardware render states,
 * textures, color/lighting components, and issuing draw/submission commands.
 */
void scene_vis_draw_sectors(u8 *arg0, u32 arg1, u8 *arg2) {
    u8 *sp_c0;
    u8 *sp_a0;
    s32 i;
    u8 *gp_obj;
    /* The original spills s0..s6 into sp+0x00..0x6F (128-bit sq) and the callees (0016E1B0 / 00168580 via 0012D2A0) later
     * copy that stale area into render-state matrices. s0/s1 hold the caller's values as in the original; the others are
     * pointers / small ints there (floats ~1e-38 = 0), so they are zeroed: leaving older floats drew the car-select
     * carousel as a solid box. */
    volatile u64 save[14];
    s32 k;

    for (k = 0; k < 14; k++) save[k] = 0;
    save[0] = (u64)(u32)r_s0;
    save[2] = (u64)(u32)r_s1;
    r_s0 = (u8 *)arg1;
    sp_c0 = *(u8 **)(arg2 + 0xc);
    sp_a0 = arg0 + (*(s32 *)(arg0 + 0x810) * 0x18) + 0x7d8;

    camera_set_model_matrix(r_s0, NULL);
    scene_vis_submit_sector(sp_a0, (u32)r_s0);

    for (i = 0; i < *(s32 *)(arg0 + 0x80c); i++) {
        u8 flags = *(u8 *)(arg0 + i * 8 + 4);
        if ((flags & 2) != 0) {
            u8 *s7_ptr;
            u8 *fp_ptr;
            u8 *node_a0;
            s16 outer_count;
            u8 *curr_outer;

            if ((flags & 4) != 0) {
                fp_ptr = *(u8 **)(sp_a0 + 0x04);
                s7_ptr = *(u8 **)(sp_a0 + 0x0c);
                r_s0 = *(u8 **)(sp_a0 + 0x14);

                gp_obj = g_render_state;
                *(u32 *)(gp_obj + 0x58c) = 0;
                *(u64 *)(gp_obj + 0x600) |= 0x200;
            } else {
                fp_ptr = *(u8 **)(sp_a0 + 0x00);
                s7_ptr = *(u8 **)(sp_a0 + 0x08);
                r_s0 = *(u8 **)(sp_a0 + 0x10);

                gp_obj = g_render_state;
                *(u32 *)(gp_obj + 0x58c) = 1;
                *(u64 *)(gp_obj + 0x600) |= 0x200;
            }

            gp_obj = g_render_state;
            *(u64 *)(gp_obj + 0x600) = 0;
            *(u64 *)(gp_obj + 0x330) = 0;
            *(u64 *)(gp_obj + 0x3f0) = 0;

            node_a0 = *(u8 **)(*(u8 **)(sp_c0 + 0x18) + i * 4);
            outer_count = **(s16 **)(node_a0 + 0x10);
            curr_outer = **(u8 ***)(node_a0 + 0x18);

            for (r_s1 = 0; r_s1 < outer_count; r_s1++) {
                u8 *sub10 = *(u8 **)(curr_outer + 0x10);
                u8 sub_flags = *(u8 *)(sub10 + 0x5f);

                if ((sub_flags & 0x10) == 0) {
                    gs_ot_select_layer(*(s8 *)(sub10 + 0x5e));
                    gs_ot_set_mode(0, *(f32 *)(arg0 + i * 8));
                }

                if ((sub_flags & 2) != 0) {
                    if (*(u32 *)(s7_ptr + 0x7f0) != 0) {
                        gs_ot_add_ref((u32)s7_ptr, *(u32 *)(s7_ptr + 0x7f0));
                    }
                } else {
                    if (*(u32 *)(fp_ptr + 0x7f0) != 0) {
                        gs_ot_add_ref((u32)fp_ptr, *(u32 *)(fp_ptr + 0x7f0));
                    }
                }

                gp_obj = g_render_state;
                *(u32 *)(gp_obj + 0x588) = (s32)*(s16 *)(*(u8 **)(curr_outer + 0x10) + 0x5c);
                *(u64 *)(gp_obj + 0x600) = (*(u64 *)(gp_obj + 0x600) | 0x100) | 0x80000000ULL;
                render_flush_dirty_state();

                gp_obj = g_render_state;
                if (*(u32 *)(gp_obj + 0x608) != 0) {
                    gs_ot_add_copy(*(u32 *)(gp_obj + 0x574), *(s32 *)((u8 *)(gp_obj) + 0x608));
                    gp_obj = g_render_state;
                    *(u32 *)(gp_obj + 0x610) += *(u32 *)(gp_obj + 0x608);
                    *(u32 *)(gp_obj + 0x574) = *(u32 *)(gp_obj + 0x570) +
                                               *(u32 *)(gp_obj + 0x614) * 160000 +
                                               *(u32 *)(gp_obj + 0x610) * 16;
                    *(u32 *)(gp_obj + 0x608) = 0;
                }

                {
                    s32 extra_val = *(s32 *)(*(u8 **)(curr_outer + 0x10) + 4);
                    if (extra_val != 0) {
                        gs_ot_add_ref(*(u32 *)(curr_outer + 0x28), extra_val >> 2);
                    }
                }

                {
                    s16 inner_count = **(s16 **)(curr_outer + 0x10);
                    if (inner_count != 0) {
                        u8 *curr_inner = **(u8 ***)(curr_outer + 0x18);
                        s32 inner_idx;

                        for (inner_idx = 0; inner_idx < inner_count; inner_idx++) {
                            u32 sp_e0, sp_e4, sp_e8, sp_ec;
                            u8 inner_sub_flags;

                            if (*(u32 *)(r_s0 + 0x7f0) != 0) {
                                gs_ot_add_ref((u32)r_s0, *(u32 *)(r_s0 + 0x7f0));
                            }

                            gp_obj = g_render_state;
                            *(u32 *)(gp_obj + 0x588) = 3;
                            *(u64 *)(gp_obj + 0x600) |= 0x100;

                            {
                                u8 *inner_sub10 = *(u8 **)(curr_inner + 0x10);
                                sp_e0 = *(u8 *)(inner_sub10 + 0x44);
                                sp_e4 = *(u8 *)(inner_sub10 + 0x45);
                                sp_e8 = *(u8 *)(inner_sub10 + 0x46);
                                sp_ec = (u32)(s32)((f32)(u32)*(u8 *)(inner_sub10 + 0x47) * 1.0f);

                                *(u32 *)(gp_obj + 0x4e0) = sp_e0;
                                *(u32 *)(gp_obj + 0x4e4) = sp_e4;
                                *(u32 *)(gp_obj + 0x4e8) = sp_e8;
                                *(u32 *)(gp_obj + 0x4ec) = sp_ec;
                            }

                            *(u64 *)(gp_obj + 0x600) |= 0x20000000ULL;

                            inner_sub_flags = *(u8 *)(*(u8 **)(curr_inner + 0x10) + 0x5f);
                            if ((inner_sub_flags & 2) != 0) {
                                *(u32 *)(gp_obj + 0x4fc) = 0x40000000;
                                *(u64 *)(gp_obj + 0x600) |= 0x40000000ULL;
                            }
                            if ((inner_sub_flags & 4) != 0) {
                                *(u32 *)(gp_obj + 0x4fc) = 0xc0000000;
                                *(u64 *)(gp_obj + 0x600) |= 0x40000000ULL;
                            }

                            *(u64 *)(gp_obj + 0x600) |= 0x80000000ULL;
                            render_flush_dirty_state();

                            gp_obj = g_render_state;
                            if (*(u32 *)(gp_obj + 0x608) != 0) {
                                gs_ot_add_copy(*(u32 *)(gp_obj + 0x574), *(s32 *)((u8 *)(gp_obj) + 0x608));
                                gp_obj = g_render_state;
                                *(u32 *)(gp_obj + 0x610) += *(u32 *)(gp_obj + 0x608);
                                *(u32 *)(gp_obj + 0x574) = *(u32 *)(gp_obj + 0x570) +
                                                           *(u32 *)(gp_obj + 0x614) * 160000 +
                                                           *(u32 *)(gp_obj + 0x610) * 16;
                                *(u32 *)(gp_obj + 0x608) = 0;
                            }

                            {
                                s32 inner_extra = *(s32 *)(*(u8 **)(curr_inner + 0x10) + 4);
                                if (inner_extra != 0) {
                                    gs_ot_add_ref(*(u32 *)(curr_inner + 0x28), inner_extra >> 2);
                                }
                            }

                            curr_inner = *(u8 **)(curr_inner + 0x24);
                        }
                    }
                }

                if (*(u32 *)(*(u8 **)(arg0 + 0x808) + 0x7f0) != 0) {
                    gs_ot_add_ref(*(u32 *)(arg0 + 0x808), *(u32 *)(*(u8 **)(arg0 + 0x808) + 0x7f0));
                }

                curr_outer = *(u8 **)(curr_outer + 0x24);
            }
        }
    }
    r_s0 = (u8 *)(u32)save[0];
    r_s1 = (s32)save[2];
}
