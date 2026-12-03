/* @orig func_00168580 0x00168580 */
#include "ps2types.h"

extern void camera_store_model_matrix(void *, void *);
extern void camera_update_view_matrix(void *);
extern s32 frustum_test_sphere(f32 *pos, u8 *boxData, u32 axisIndex, f32 radius);
extern void camera_update_mvp_matrix(void *);
extern void camera_apply_model_matrix(void *);
extern void render_apply_lighting(f32, void *, void *, void *, s8);
extern void render_flush_dirty_state(void);
extern void gs_ot_select_layer(u8);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void gs_ot_add_ref(u32, s32);
extern void render_build_draw_constants(s32, void *, void *, u16, u32 *, u32 *);
extern s32 tex_bank_get(s32);
extern s32 tex_bank_find_by_id(s32, s32);

/* The original uses $f20..$f22 only: keep GCC off $f23+ (callees spill them). */
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

void render_obj_draw(u8 *arg0, u32 *arg1) {
    void *light_ptr;
    s32 model_root, cur_group, num_groups, g_idx, m_idx, num_meshes, s_idx, num_sub;
    s32 alpha_val, clip_mode, shd_ready, tex_info, pal_base, pal_entry, cnt;
    f32 fade_val, env_alpha, radius, f_tmp;
    s8 flag_120, c_res;
    u32 *gs_ctx;
    f32 center_pt[4];
    u64 val64, tex0, clamp, miptbp;
    u32 s_184, s_15d, s_182, s_183;
    u8 **mesh_node;
    u8 *sub_node;
    /* 0012D2A0 fills these only partly and they are copied whole into the GS context: they must be the original's
       own slots sp+336 / sp+400 (stale bytes included). frame_parity grows this frame to the original 496 bytes at
       the top, and its own size stays below 336, so they are untouched padding. */
    u32 *mat_a, *mat_b;
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); mat_a = (__typeof__(mat_a))(sb_ + 336); }   /* opaque $sp + 336 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); mat_b = (__typeof__(mat_b))(sb_ + 400); }   /* opaque $sp + 400 */
    light_ptr = *(void **)(arg0 + 0x74);
    shd_ready = 0;
    if (light_ptr == (void *)0) {
        light_ptr = &GP8(0xCA0);
    }
    model_root = *(s32 *)(*(s32 *)(arg0 + 0x70) + (s8)arg0[0x88] * 4 + 0x10);
    env_alpha = 0.0f;

    if ((s8)arg0[0x88] == 0) {
        fade_val = *(f32 *)(arg0 + 0x84);
        f_tmp = (fade_val < 0.5f) ? 0.0f : ((fade_val - 0.5f) * 2.0f);
        alpha_val = (s32)(f_tmp * 48.0f) + 0x50;
        if (GP8(0xD68) != 0) {
            alpha_val = (s32)(GPF32(0xD64) * 128.0f);
        }
        fade_val = 1.0f - fade_val;
        if (GPF32(-0xE24) > 0.5f) {
            if (GPF32(-0xE24) > 0.75f) {
                fade_val = 0.0f;
            } else {
                fade_val = fade_val * (0.75f - GPF32(-0xE24)) * 4.0f;
            }
        }
        if ((s32)GP32(0xAE0) < 2) {
            env_alpha = fade_val * 0.5f;
            flag_120 = (env_alpha > 0.0f) ? 1 : 0;
        } else {
            flag_120 = 0;
            if ((*(u32 *)(arg0 + 0x78) & 0x100) != 0) {
                fade_val = 0.0f;
            }
            alpha_val = 0x80;
        }
    } else {
        alpha_val = 0x80;
        fade_val = 0.0f;
        flag_120 = 0;
    }

    gs_ctx = (u32 *)GP32(-0x7B50);
    *(u64 *)(gs_ctx + 0x180) = 0;
    *(u64 *)(gs_ctx + 0xCC) = 0;
    *(u64 *)(gs_ctx + 0xFC) = 0;

    camera_store_model_matrix(arg1, arg0);
    camera_update_view_matrix(arg1);

    f_tmp = ((*(u32 *)(arg0 + 0x78) & 2) != 0) ? *(f32 *)(arg0 + 0x6C) : 1.0f;
    radius = *(f32 *)(*(s32 *)(arg0 + 0x70) + 0x60) * f_tmp;

    {
        f32 *m = (f32 *)(arg1 + 0x10);
        f32 *p = (f32 *)(*(s32 *)(arg0 + 0x70) + 0x50);
        center_pt[0] = m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12] * p[3];
        center_pt[1] = m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13] * p[3];
        center_pt[2] = m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14] * p[3];
        center_pt[3] = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15] * p[3];
    }

    c_res = (u8)frustum_test_sphere(center_pt, (u8 *)arg1, 0, radius);
    if (c_res == 1) {
        return;
    }
    clip_mode = 0;
    if (c_res == 2) {
        clip_mode = ((u8)frustum_test_sphere(center_pt, (u8 *)arg1, 2, radius) == 2) ? 1 : 0;
    } else if (c_res == 3) {
        clip_mode = 1;
    }

    if (clip_mode == 0) {
        if (radius < ((f32 *)arg1)[0x12D] * center_pt[2]) {
            return;
        }
        camera_update_mvp_matrix(arg1);
        clip_mode = 1;
    } else {
        camera_apply_model_matrix(arg1);
        gs_ctx = (u32 *)GP32(-0x7B50);
        clip_mode = 0;
        for (g_idx = 0; g_idx < 16; g_idx++) {
            gs_ctx[0x28 + g_idx] = arg1[0x30 + g_idx];
        }
        *(u64 *)(gs_ctx + 0x180) |= 4ULL;
        if (*(u8 *)(gs_ctx + 0x38) != 1) {
            *(u8 *)(gs_ctx + 0x38) = 1;
            *(u64 *)(gs_ctx + 0x180) |= 4ULL;
        }
    }

    render_apply_lighting(env_alpha, arg1, arg0, light_ptr, flag_120);
    gs_ctx = (u32 *)GP32(-0x7B50);
    if (arg1 == (u32 *)0) {
        gs_ctx[0] = 0x3F800000; gs_ctx[1] = 0; gs_ctx[2] = 0; gs_ctx[3] = 0;
        gs_ctx[4] = 0; gs_ctx[5] = 0x3F800000; gs_ctx[6] = 0; gs_ctx[7] = 0;
        gs_ctx[8] = 0; gs_ctx[9] = 0; gs_ctx[10] = 0x3F800000; gs_ctx[11] = 0;
        gs_ctx[12] = 0; gs_ctx[13] = 0; gs_ctx[14] = 0; gs_ctx[15] = 0x3F800000;
    } else {
        for (g_idx = 0; g_idx < 16; g_idx++) {
            gs_ctx[g_idx] = arg1[g_idx];
        }
    }
    *(u64 *)(gs_ctx + 0x180) |= 1ULL;
    if (*(u8 *)(gs_ctx + 0x10) != 1) {
        *(u8 *)(gs_ctx + 0x10) = 1;
        *(u64 *)(gs_ctx + 0x180) |= 1ULL;
    }

    val64 = ((u64)alpha_val << 32) | 100ULL;
    *(u64 *)(gs_ctx + 0xA0) = val64;
    *(u64 *)(gs_ctx + 0xCC) |= 0x40000ULL;
    *(u64 *)(gs_ctx + 0xD0) = val64;
    *(u64 *)(gs_ctx + 0xFC) |= 0x40000ULL;

    *(u64 *)(gs_ctx + 0xC8) = ((u64)(s32)(((f32 *)arg1)[0x16E] * 16.0f) << 32) | ((u64)arg1[0x16D] << 19) | 0x16CULL;
    *(u64 *)(gs_ctx + 0xCC) |= 0x4000ULL;
    *(u64 *)(gs_ctx + 0xF8) = ((u64)(s32)(((f32 *)arg1)[0x16E] * 16.0f) << 32) | ((u64)arg1[0x16D] << 19) | 0x160ULL;
    *(u64 *)(gs_ctx + 0xFC) |= 0x4000ULL;

    *(u32 *)0x700007F0 = 0;
    s_184 = gs_ctx[0x184];
    s_15d = gs_ctx[0x15D];
    s_182 = gs_ctx[0x182];
    s_183 = gs_ctx[0x183];
    gs_ctx[0x184] = 0;
    gs_ctx[0x15D] = 0x70000000;
    gs_ctx[0x182] = 0;
    gs_ctx[0x183] = 0x7F;
    render_flush_dirty_state();
    gs_ctx = (u32 *)GP32(-0x7B50);
    *(u32 *)0x700007F0 = gs_ctx[0x182];
    gs_ctx[0x184] = s_184;
    gs_ctx[0x15D] = s_15d;
    gs_ctx[0x182] = s_182;
    gs_ctx[0x183] = s_183;
    gs_ctx[0x163] = clip_mode;
    *(u64 *)(gs_ctx + 0x180) |= 0x200ULL;

    num_groups = **(s16 **)(model_root + 0x10);
    cur_group = **(s32 **)(model_root + 0x18);
    if (**(s16 **)(cur_group + 0x10) == 0) {
        num_groups = 1;
        cur_group = model_root;
    }

    for (g_idx = 0; g_idx < num_groups; g_idx++) {
        num_meshes = **(s16 **)(cur_group + 0x10);
        mesh_node = (u8 **)**(u32 **)(cur_group + 0x18);
        for (m_idx = 0; m_idx < num_meshes; m_idx++) {
            u8 *m_info = mesh_node[4];
            if ((m_info[0x5F] & 0x10) == 0) {
                f32 *m = (f32 *)(arg1 + 0x10);
                f32 *p = (f32 *)mesh_node;
                f32 z_val = m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14] * p[3];
                gs_ot_select_layer(m_info[0x5E]);
                gs_ot_set_mode(0, z_val + *(f32 *)(m_info + 0x58));
            }
            if (*(u32 *)0x700007F0 != 0) {
                gs_ot_add_copy(0x70000000, *(s32 *)(0x70000000 + 0x7F0));
            }
            gs_ctx = (u32 *)GP32(-0x7B50);
            if (flag_120 == 0 || (m_info[0x5F] & 8) == 0) {
                gs_ctx[0x162] = *(s16 *)(m_info + 0x5C);
            } else {
                gs_ctx[0x162] = 2;
            }
            *(u64 *)(gs_ctx + 0x180) |= 0x80000100ULL;
            render_flush_dirty_state();
            gs_ctx = (u32 *)GP32(-0x7B50);
            if (gs_ctx[0x182] != 0) {
                gs_ot_add_copy(gs_ctx[0x15D], (s32)gs_ctx[0x182]);
                gs_ctx = (u32 *)GP32(-0x7B50);
                gs_ctx[0x184] += gs_ctx[0x182];
                gs_ctx = (u32 *)GP32(-0x7B50);
                gs_ctx[0x15D] = gs_ctx[0x15C] + gs_ctx[0x185] * 160000 + gs_ctx[0x184] * 16;
                ((u32 *)GP32(-0x7B50))[0x182] = 0;
            }
            cnt = *(s32 *)(m_info + 4);
            if (cnt != 0) {
                gs_ot_add_ref((u32)mesh_node[10], cnt >> 2);
            }

            if (fade_val > 0.0f && *(s16 *)m_info != 0) {
                num_sub = *(s16 *)m_info;
                sub_node = *(u8 **)mesh_node[6];
                for (s_idx = 0; s_idx < num_sub; s_idx++) {
                    if (!shd_ready) {
                        render_build_draw_constants(0, arg1, arg0, *(u16 *)(arg0 + 0x8A), mat_a, mat_b);
                        gs_ctx = (u32 *)GP32(-0x7B50);
                        for (cnt = 0; cnt < 16; cnt++) {
                            gs_ctx[0x78 + cnt] = mat_a[cnt];
                            gs_ctx[0x8C + cnt] = mat_b[cnt];
                        }
                        *(u64 *)(gs_ctx + 0x180) |= 0x40ULL;
                        if (*(u8 *)(gs_ctx + 0x88) != 1) {
                            *(u8 *)(gs_ctx + 0x88) = 1;
                            *(u64 *)(gs_ctx + 0x180) |= 0x40ULL;
                        }
                        *(u64 *)(gs_ctx + 0x180) |= 0x80ULL;
                        if (*(u8 *)(gs_ctx + 0x9C) != 1) {
                            *(u8 *)(gs_ctx + 0x9C) = 1;
                            *(u64 *)(gs_ctx + 0x180) |= 0x80ULL;
                        }
                        *(u8 *)(gs_ctx + 0xA9) = (*(u8 *)(gs_ctx + 0xA9) & 0xFE) | 1;
                        *(u64 *)(gs_ctx + 0xCC) |= 0x1000ULL;
                        *(u8 *)(gs_ctx + 0xD9) = (*(u8 *)(gs_ctx + 0xD9) & 0xFE) | 1;
                        *(u64 *)(gs_ctx + 0xFC) |= 0x1000ULL;

                        if (GP8(0xACE) == 0) {
                            tex_info = ((s32 *)&GP8(0x7E0))[(*(u16 *)(arg0 + 0x8A) >> 4) & 3];
                            pal_base = tex_bank_get(1);
                        } else {
                            pal_base = tex_bank_get(1);
                            tex_info = *(s32 *)(pal_base + 0x0C) + tex_bank_find_by_id(pal_base, 0xA28) * 0x48;
                        }
                        pal_entry = *(s8 *)(tex_info + 0x44) * 12 + *(s32 *)(pal_base + 0x10);
                        tex0 = ((u64)*(s16 *)(pal_entry + 10) << 51) |
                               ((u64)*(s8 *)(tex_info + 0x43) << 30) |
                               ((u64)*(s8 *)(tex_info + 0x42) << 26) |
                               ((u64)*(s8 *)(tex_info + 0x30) << 20) |
                               (u64)*(s16 *)(tex_info + 8) |
                               ((u64)*(s16 *)(tex_info + 10) << 14) |
                               0x400000000ULL |
                               ((u64)*(s16 *)(pal_entry + 6) << 37) |
                               0x2000000000000000ULL;
                        clamp = (u64)((*(u8 *)(tex_info + 0x47) & 1) != 0) |
                                ((u64)((*(u8 *)(tex_info + 0x47) & 2) != 0) << 2);
                        miptbp = ((u64)*(s16 *)(tex_info + 0x2E) << 54) |
                                 ((u64)*(s16 *)(tex_info + 0x2C) << 40) |
                                 ((u64)*(s16 *)(tex_info + 0x22) << 34) |
                                 ((u64)*(s16 *)(tex_info + 0x20) << 20) |
                                 (u64)*(s16 *)(tex_info + 0x14) |
                                 ((u64)*(s16 *)(tex_info + 0x16) << 14);
                        gs_ctx = (u32 *)GP32(-0x7B50);
                        *(u64 *)(gs_ctx + 0xC4) = tex0;
                        *(u64 *)(gs_ctx + 0xBC) = clamp;
                        *(u64 *)(gs_ctx + 0xC0) = miptbp;
                        gs_ctx[0xCE] = 1;
                        *(u64 *)(gs_ctx + 0xCC) |= 0x10000ULL;
                        *(u64 *)(gs_ctx + 0xF4) = tex0;
                        *(u64 *)(gs_ctx + 0xEC) = clamp;
                        *(u64 *)(gs_ctx + 0xF0) = miptbp;
                        gs_ctx[0xFE] = 1;
                        *(u64 *)(gs_ctx + 0xFC) |= 0x10000ULL;
                        *(u64 *)(gs_ctx + 0xC8) = ((u64)(s32)(((f32 *)arg1)[0x16E] * 16.0f) << 32) | ((u64)arg1[0x16D] << 19) | 0x6CULL;
                        *(u64 *)(gs_ctx + 0xCC) |= 0x4000ULL;
                        *(u64 *)(gs_ctx + 0xF8) = ((u64)(s32)(((f32 *)arg1)[0x16E] * 16.0f) << 32) | ((u64)arg1[0x16D] << 19) | 0x60ULL;
                        *(u64 *)(gs_ctx + 0xFC) |= 0x4000ULL;

                        *(u32 *)0x70000FF0 = 0;
                        s_184 = gs_ctx[0x184];
                        s_15d = gs_ctx[0x15D];
                        s_182 = gs_ctx[0x182];
                        s_183 = gs_ctx[0x183];
                        gs_ctx[0x184] = 0;
                        gs_ctx[0x15D] = 0x70000800;
                        gs_ctx[0x182] = 0;
                        gs_ctx[0x183] = 0x7F;
                        render_flush_dirty_state();
                        shd_ready = 1;
                        gs_ctx = (u32 *)GP32(-0x7B50);
                        *(u32 *)0x70000FF0 = gs_ctx[0x182];
                        gs_ctx[0x184] = s_184;
                        gs_ctx[0x15D] = s_15d;
                        gs_ctx[0x182] = s_182;
                        gs_ctx[0x183] = s_183;
                    }
                    if (*(u32 *)0x70000FF0 != 0) {
                        gs_ot_add_copy(0x70000800, *(s32 *)(0x70000800 + 0x7F0));
                    }
                    gs_ctx = (u32 *)GP32(-0x7B50);
                    gs_ctx[0x162] = 3;
                    *(u64 *)(gs_ctx + 0x180) |= 0x100ULL;
                    {
                        /* integer RGBA built in the original's slot sp+464, then copied as one qword */
                        u8 *s_info = *(u8 **)(sub_node + 0x10);
                        u32 *rgba;
                        { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); rgba = (__typeof__(rgba))(sb_ + 464); }   /* opaque $sp + 464 */
                        rgba[0] = s_info[0x44];
                        rgba[1] = s_info[0x45];
                        rgba[2] = s_info[0x46];
                        rgba[3] = (u32)(s32)((f32)s_info[0x47] * fade_val);
                        *(u128 *)(gs_ctx + 0x138) = *(const u128 *)rgba;
                    }
                    *(u64 *)(gs_ctx + 0x180) |= 0xA0000000ULL;
                    render_flush_dirty_state();
                    gs_ctx = (u32 *)GP32(-0x7B50);
                    if (gs_ctx[0x182] != 0) {
                        gs_ot_add_copy(gs_ctx[0x15D], (s32)gs_ctx[0x182]);
                        gs_ctx = (u32 *)GP32(-0x7B50);
                        gs_ctx[0x184] += gs_ctx[0x182];
                        gs_ctx = (u32 *)GP32(-0x7B50);
                        gs_ctx[0x15D] = gs_ctx[0x15C] + gs_ctx[0x185] * 160000 + gs_ctx[0x184] * 16;
                        ((u32 *)GP32(-0x7B50))[0x182] = 0;
                    }
                    cnt = *(s32 *)(*(s32 *)(sub_node + 0x10) + 4);
                    if (cnt != 0) {
                        gs_ot_add_ref(*(u32 *)(sub_node + 0x28), cnt >> 2);
                    }
                    if (*(s32 *)(GP32(0xD60) + 0x7F0) != 0) {
                        gs_ot_add_ref(GP32(0xD60), *(s32 *)(GP32(0xD60) + 0x7F0));
                    }
                    sub_node = *(u8 **)(sub_node + 0x24);
                }
            }
            mesh_node = (u8 **)mesh_node[9];
        }
        cur_group = *(s32 *)(cur_group + 0x24);
    }
}
