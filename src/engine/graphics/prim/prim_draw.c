/* @orig func_0016FD80 0x0016FD80 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

/**
 * prim_draw - transform immediate-mode 2D/3D vertices, build VIF/GIF packets, and submit to GS OT.
 *
 * Transforms `num_verts` vertices by g_prim_ctx->custom_matrix (or screen_mtx at +0x00 if NULL),
 * projects by 1/w, writes VIF DIRECT + GIF vertex packets into g_prim_ctx->dma_cursor, and
 * queues the packet via gs_ot_add_ref.
 * 28 callers.
 * @orig func_0016FD80
 */

extern PrimContext *g_prim_ctx; /* D_001EB0B0 ($gp-0x6640) */
extern u8 D_001EB0B8[];             /* $gp-0x6638 */
extern u8 D_00201530[];
extern u8 D_00210F30[];

extern void gs_ot_add_ref(u32 *buf, s32 qwc); /* func_0012C290 */

void prim_draw(u32 flags, void *in_verts, void *in_colors, void *in_st, s32 num_verts) {
    PrimContext *pb = g_prim_ctx;
    float *v_out;
    float *st_out;
    float *st_in;
    float *v_in;
    u128 *mat;
    u128 m0, m1, m2, m3;
    s32 i;
    u32 prev_clip;
    s32 start_count;
    s32 tag_index;
    s32 diff;

    mat = (u128 *)pb->custom_matrix;
    if (mat == NULL) {
        mat = (u128 *)pb;
    }

    for (i = 0; i < num_verts; i++) {
        v_in = (float *)((u8 *)in_verts + i * 16);
        v_out = (float *)(D_00201530 + i * 16);

        ps2_vmul_mat4x4_v4(v_out, (const f32 *)mat, v_in);

        if (v_out[3] != 1.0f) {
            float inv_w = 1.0f / v_out[3];
            v_out[0] *= inv_w;
            v_out[1] *= inv_w;
            v_out[2] *= inv_w;
            v_out[3] = inv_w;

            if (in_st != NULL) {
                st_in = (float *)((u8 *)in_st + i * 16);
                st_out = (float *)(D_00210F30 + i * 16);
                st_out[0] = inv_w * st_in[0];
                st_out[1] = inv_w * st_in[1];
            }
        } else {
            if (in_st != NULL) {
                st_in = (float *)((u8 *)in_st + i * 16);
                st_out = (float *)(D_00210F30 + i * 16);
                st_out[0] = st_in[0];
                st_out[1] = st_in[1];
            }
        }
    }

    start_count = pb->qwc_count;
    pb->dma_cursor[pb->qwc_count++] = 0x13000000;
    pb->dma_cursor[pb->qwc_count++] = 0;

    tag_index = pb->qwc_count - 1;

    /* VIF tag & GIFtag */
    pb->dma_cursor[pb->qwc_count + 0] = 1;
    pb->dma_cursor[pb->qwc_count + 1] = 0x10000000;
    pb->dma_cursor[pb->qwc_count + 2] = 0x0000000e;
    pb->dma_cursor[pb->qwc_count + 3] = 0;
    pb->qwc_count += 4;

    pb->dma_cursor[pb->qwc_count + 0] = 0;
    pb->dma_cursor[pb->qwc_count + 1] = 0;
    pb->dma_cursor[pb->qwc_count + 2] = 0x0000003f;
    pb->dma_cursor[pb->qwc_count + 3] = 0;
    pb->qwc_count += 4;

    {
        u64 gif1 = (u64)(u32)num_verts | 0x400000008000ULL | ((u64)(flags & 0xff) << 47) | 0x3000000000000000ULL;
        pb->dma_cursor[pb->qwc_count + 0] = (u32)gif1;
        pb->dma_cursor[pb->qwc_count + 1] = (u32)(gif1 >> 32);
        pb->dma_cursor[pb->qwc_count + 2] = 0x00000412;
        pb->dma_cursor[pb->qwc_count + 3] = 0;
        pb->qwc_count += 4;
    }

    prev_clip = 0;
    for (i = 0; i < num_verts; i++) {
        void *col_src;
        u32 clip;
        float fx, fy, fz;
        u128 col_raw;

        /* STQ */
        st_out = (float *)(D_00210F30 + i * 16);
        v_out = (float *)(D_00201530 + i * 16);

        pb->dma_cursor[pb->qwc_count + 0] = *(u32 *)&st_out[0];
        pb->dma_cursor[pb->qwc_count + 1] = *(u32 *)&st_out[1];
        pb->dma_cursor[pb->qwc_count + 2] = *(u32 *)&v_out[3];
        pb->dma_cursor[pb->qwc_count + 3] = 0;
        pb->qwc_count += 4;

        if (in_colors == NULL) {
            col_src = (void *)&pb->default_color_u[0];
        } else {
            col_src = (void *)((u8 *)in_colors + i * 16);
        }

        {
            const f32 *cf = (const f32 *)col_src;
            s32 *ci = (s32 *)&col_raw;
            for (int k = 0; k < 4; k++) {
                ci[k] = (s32)(cf[k] * 255.0f);
            }
        }

        pb->dma_cursor[pb->qwc_count + 0] = ((u32 *)&col_raw)[0];
        pb->dma_cursor[pb->qwc_count + 1] = ((u32 *)&col_raw)[1];
        pb->dma_cursor[pb->qwc_count + 2] = ((u32 *)&col_raw)[2];
        pb->dma_cursor[pb->qwc_count + 3] = ((u32 *)&col_raw)[3];
        pb->qwc_count += 4;

        fx = v_out[0];
        fy = v_out[1];
        fz = v_out[2];

        clip = 0;
        if (fx < 0.0f || fy < 0.0f || fz < 0.0f || fx >= 4096.0f || fy >= 4096.0f) {
            clip = 1;
        }

        pb->dma_cursor[pb->qwc_count + 0] = (s32)(fx * 16.0f);
        pb->dma_cursor[pb->qwc_count + 1] = (s32)(fy * 16.0f);
        pb->dma_cursor[pb->qwc_count + 2] = ((s32)fz) << 4;
        pb->dma_cursor[pb->qwc_count + 3] = (prev_clip | clip) << 15;

        if (prev_clip != 0) {
            u8 b0 = flags & 0xff;
            u8 b1 = D_001EB0B8[b0 * 2];
            if (i > (s32)b1) {
                u8 b2 = D_001EB0B8[b0 * 2 + 1];
                if (((u32)(i - b1) % (u32)b2) == 0) {
                    /* keep flag */
                }
            }
        }

        pb->qwc_count += 4;
        prev_clip = clip;
    }

    pb->dma_cursor[tag_index] = ((u32)((pb->qwc_count - tag_index) - 1) >> 2) | 0x50000000; /* srl */

    while (((pb->qwc_count - start_count) & 3) != 0) {
        pb->dma_cursor[pb->qwc_count++] = 0;
    }

    diff = pb->qwc_count - start_count;
    if (diff < 0) {
        diff += 3;
    }
    gs_ot_add_ref(&pb->dma_cursor[start_count], diff >> 2);
}
