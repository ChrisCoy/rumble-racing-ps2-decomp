/* @orig func_001AA990 0x001AA990 */
#include "ps2types.h"

extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8, f32); /* func_0012C270 */
extern s32 fx_tex_get_handle(s32); /* func_0012EB20 */
extern u32 tex_bank_get(s32 index); /* func_00164530 */
extern void camera_set_model_matrix(s32, f32 *); /* func_00154E30 */
extern void camera_update_frustum_planes(u32 *cam, void *arg1); /* naked def is void(void); reads $a0, $a1 */
extern void render_load_matrix_block(u32 *); /* func_0012DDA0 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void spr_vif_flush(void); /* func_001C0530 */
extern s32 camera_project_point(s32, f32 *, f32 *); /* func_00154D10 */

extern void *D_001ED940;

typedef struct {
    f32 pos[4];
    s32 clip_flag;
} __attribute__((aligned(16))) ProjResult_1AA990;

static inline void vu0_mat4_mul_mat4_1AA990(void *dst, const void *matA, const void *matB) {
    f32 *d = (f32 *)dst;
    const f32 *a = (const f32 *)matA;
    const f32 *b = (const f32 *)matB;
    s32 c;
    for (c = 0; c < 4; c++) {
        ps2_vmul_mat4x4_v4(d + c * 4, b, a + c * 4);
    }
}

static inline void vu0_mat4_mul_vec_1AA990(void *dst, const void *mat, const void *vec) {
    ps2_vmul_mat4x4_v4((f32 *)dst, (const f32 *)mat, (const f32 *)vec);
}

void fx_bolt_emitter_render(u8 *arg0, u8 *arg1) {
    s32 mgr_c260;
    u32 *cam_ptr;
    u32 *gs_ctx;
    f32 mat[16] __attribute__((aligned(16)));
    f32 col[4] __attribute__((aligned(16)));
    u32 pkt[4];
    ProjResult_1AA990 out_pt;
    f32 pt[4] __attribute__((aligned(16)));
    f32 xform_pt[4] __attribute__((aligned(16)));
    s32 tex_info, pal_base, pal_entry;
    u64 tex0, clamp, miptbp;
    s32 i, count;
    u32 *src_pt, *dst_entry;
    f32 a0, a1;

    mgr_c260 = GP32(-0x3DA0);
    cam_ptr = (u32 *)GP32(0x3B0);

    if (*(s32 *)(arg1 + 0x68) > 1 && (*(u32 *)(arg1 + 0x78) & 1) == 0) {
        if (*(s32 *)(arg0 + 0x30) == 3) {
            vu0_mat4_mul_mat4_1AA990(mat, arg1, *(const void **)(arg0 + 0x10));
        } else {
            for (i = 0; i < 16; i++) {
                mat[i] = ((f32 *)arg1)[i];
            }
        }

        col[0] = 200.0f;
        col[1] = 200.0f;
        col[2] = 255.0f;
        col[3] = 255.0f * (*(f32 *)(arg1 + 0x6C) * *(f32 *)(arg1 + 0x70));

        gs_ot_select_layer(1);
        gs_ot_set_mode(2, 0.0f);

        gs_ctx = (u32 *)GP32(-0x7B50);
        *(u64 *)(gs_ctx + 0x164) = 600;
        *(u8 *)(gs_ctx + 0x168) &= 0xFE;
        *(u64 *)(gs_ctx + 0x180) |= 0x20000ULL;

        tex_info = fx_tex_get_handle(0x14);
        pal_base = tex_bank_get(0);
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
        *(u64 *)(gs_ctx + 0xA0) = 0x48ULL;
        *(u64 *)(gs_ctx + 0xCC) |= 0x40000ULL;
        *(u64 *)(gs_ctx + 0xD0) = 0x48ULL;
        *(u64 *)(gs_ctx + 0xFC) |= 0x40000ULL;
        gs_ctx[0x162] = 9;
        *(u64 *)(gs_ctx + 0x180) |= 0x100ULL;
        gs_ctx[0x163] = 0;
        *(u64 *)(gs_ctx + 0x180) |= 0x200ULL;

        camera_set_model_matrix(0, mat);

        gs_ctx = (u32 *)GP32(-0x7B50);
        if (cam_ptr == (u32 *)0) {
            gs_ctx[0] = 0x3F800000; gs_ctx[1] = 0; gs_ctx[2] = 0; gs_ctx[3] = 0;
            gs_ctx[4] = 0; gs_ctx[5] = 0x3F800000; gs_ctx[6] = 0; gs_ctx[7] = 0;
            gs_ctx[8] = 0; gs_ctx[9] = 0; gs_ctx[10] = 0x3F800000; gs_ctx[11] = 0;
            gs_ctx[12] = 0; gs_ctx[13] = 0; gs_ctx[14] = 0; gs_ctx[15] = 0x3F800000;
        } else {
            for (i = 0; i < 16; i++) {
                gs_ctx[i] = cam_ptr[i];
            }
        }
        *(u64 *)(gs_ctx + 0x180) |= 1ULL;
        if (*(u8 *)(gs_ctx + 0x10) != 1) {
            *(u8 *)(gs_ctx + 0x10) = 1;
            *(u64 *)(gs_ctx + 0x180) |= 1ULL;
        }

        camera_update_frustum_planes(cam_ptr, NULL);
        render_load_matrix_block(cam_ptr);

        gs_ctx = (u32 *)GP32(-0x7B50);
        *(u64 *)(gs_ctx + 0x180) |= 0x80000000ULL;
        *(u8 *)(gs_ctx + 0xA9) = (*(u8 *)(gs_ctx + 0xA9) & 0xFE) | 1;
        *(u64 *)(gs_ctx + 0xCC) |= 0x1000ULL;
        *(u8 *)(gs_ctx + 0xD9) = (*(u8 *)(gs_ctx + 0xD9) & 0xFE) | 1;
        *(u64 *)(gs_ctx + 0xFC) |= 0x1000ULL;
        gs_ctx[0x154] = 0x45000000;
        gs_ctx[0x155] = 0x45000000;
        gs_ctx[0x156] = 0x44FA0052;
        gs_ctx[0x157] = 0x44FA0000;
        *(u64 *)(gs_ctx + 0x180) |= 0x2000000000ULL;
        gs_ctx[0x15A] = cam_ptr[0x11A];
        ((f32 *)gs_ctx)[0x159] = ((f32 *)cam_ptr)[0x11F] * ((f32 *)cam_ptr)[0x127];
        *(u64 *)(gs_ctx + 0x180) |= 0x4000000000ULL;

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

        spr_vif_flush();
        *(u8 *)(mgr_c260 + 0x10) = 5;
        *(void **)(mgr_c260 + 0x0C) = &D_001ED940;
        ((void (*)(void))(**(u32 **)(mgr_c260 + 0x0C)))();
        ((void (*)(u32 *))(*(u32 *)(*(s32 *)(mgr_c260 + 0x0C) + 0x0C)))(pkt);
        pkt[1] = 1;
        pkt[0] = *(u32 *)(arg1 + 0x68);
        pkt[3] = (u32)col;
        pkt[2] = *(u32 *)(arg1 + 0x60);
        ((void (*)(u32 *))(*(u32 *)(*(s32 *)(mgr_c260 + 0x0C) + 4)))(pkt);
        spr_vif_flush();

        if (*(s32 *)(arg0 + 0x68) != 0xD) {
            src_pt = (u32 *)(*(s32 *)(arg1 + 0x60) + (*(s32 *)(arg1 + 0x68) - 1) * 16);
            pt[0] = ((f32 *)src_pt)[0];
            pt[1] = ((f32 *)src_pt)[1];
            pt[2] = ((f32 *)src_pt)[2];
            pt[3] = 1.0f;
            if (camera_project_point(0, pt, out_pt.pos) == 0 && out_pt.clip_flag == 0) {
                vu0_mat4_mul_vec_1AA990(xform_pt, mat, pt);
                a0 = *(f32 *)(arg1 + 0x6C);
                a1 = *(f32 *)(arg1 + 0x70);
                count = *(s32 *)(GP32(0x33A0) + 0x1E00);
                if (count < 0xA0) {
                    *(s32 *)(GP32(0x33A0) + 0x1E00) = count + 1;
                    dst_entry = (u32 *)(GP32(0x33A0) + count * 0x30);
                    dst_entry[4] = ((s32)(255.0f * (a0 * a1)) << 24) | 0xFFD8D8;
                    dst_entry[5] = 0;
                    ((f32 *)dst_entry)[0] = xform_pt[0];
                    ((f32 *)dst_entry)[1] = xform_pt[1];
                    ((f32 *)dst_entry)[2] = xform_pt[2];
                    ((f32 *)dst_entry)[3] = xform_pt[3];
                    dst_entry[6] = 0;
                    dst_entry[7] = *(u32 *)(arg0 + 0x6C);
                    dst_entry[8] = 0;
                    *((u8 *)dst_entry + 0x24) = 0;
                    *((u8 *)dst_entry + 0x26) = 0;
                    *((u8 *)dst_entry + 0x25) = arg0[0x68];
                }
            }
        }

        if (*(s32 *)(arg0 + 0x38) != 0xD) {
            src_pt = *(u32 **)(arg1 + 0x60);
            pt[0] = ((f32 *)src_pt)[0];
            pt[1] = ((f32 *)src_pt)[1];
            pt[2] = ((f32 *)src_pt)[2];
            pt[3] = 1.0f;
            if (camera_project_point(0, pt, out_pt.pos) == 0 && out_pt.clip_flag == 0) {
                vu0_mat4_mul_vec_1AA990(xform_pt, mat, pt);
                a0 = *(f32 *)(arg1 + 0x6C);
                a1 = *(f32 *)(arg1 + 0x70);
                count = *(s32 *)(GP32(0x33A0) + 0x1E00);
                if (count < 0xA0) {
                    *(s32 *)(GP32(0x33A0) + 0x1E00) = count + 1;
                    dst_entry = (u32 *)(GP32(0x33A0) + count * 0x30);
                    dst_entry[4] = ((s32)(255.0f * (a0 * a1)) << 24) | 0xFFD8D8;
                    dst_entry[5] = 0;
                    ((f32 *)dst_entry)[0] = xform_pt[0];
                    ((f32 *)dst_entry)[1] = xform_pt[1];
                    ((f32 *)dst_entry)[2] = xform_pt[2];
                    ((f32 *)dst_entry)[3] = xform_pt[3];
                    dst_entry[6] = 0;
                    dst_entry[7] = *(u32 *)(arg0 + 0x3C);
                    dst_entry[8] = 0x3FC90FDB;
                    *((u8 *)dst_entry + 0x24) = 0;
                    *((u8 *)dst_entry + 0x26) = 0;
                    *((u8 *)dst_entry + 0x25) = arg0[0x38];
                }
            }
        }

        gs_ctx = (u32 *)GP32(-0x7B50);
        *(u8 *)(gs_ctx + 0xA9) &= 0xFE;
        *(u64 *)(gs_ctx + 0xCC) |= 0x1000ULL;
        *(u8 *)(gs_ctx + 0xD9) &= 0xFE;
        *(u64 *)(gs_ctx + 0xFC) |= 0x1000ULL;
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
    }
}
