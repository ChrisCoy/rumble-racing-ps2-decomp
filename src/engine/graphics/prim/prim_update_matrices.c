/* @orig func_00170400 0x00170400 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

extern PrimContext *g_prim_ctx; /* D_001EB0B0 */

/**
 * prim_update_matrices - rebuild g_prim_ctx->screen_mtx (+0x00) and norm_mtx (+0x40).
 *
 * Maps normalized 2D coordinates to GS 12.4 screen coordinates centred at (2048, 2048) using
 * screen_w/h, vp_x/y/w/h, aspect_x/y, and scale_x/y; Z scale = 0x4B7FFFFF (24-bit Z max).
 * norm_mtx scales X/Y by 1/1748.0f with Z scale 1.0f.
 * 7 callers.
 * @orig func_00170400
 */
void prim_update_matrices(void) {
    PrimContext *ctx = g_prim_ctx;
    s32 half_w;
    s32 half_h;

    /* Initialize screen_mtx to identity */
    ctx->screen_mtx[0][0] = 1.0f;
    ctx->screen_mtx[0][1] = 0.0f;
    ctx->screen_mtx[0][2] = 0.0f;
    ctx->screen_mtx[0][3] = 0.0f;

    ctx->screen_mtx[1][0] = 0.0f;
    ctx->screen_mtx[1][1] = 1.0f;
    ctx->screen_mtx[1][2] = 0.0f;
    ctx->screen_mtx[1][3] = 0.0f;

    ctx->screen_mtx[2][0] = 0.0f;
    ctx->screen_mtx[2][1] = 0.0f;
    ctx->screen_mtx[2][2] = 1.0f;
    ctx->screen_mtx[2][3] = 0.0f;

    ctx->screen_mtx[3][0] = 0.0f;
    ctx->screen_mtx[3][1] = 0.0f;
    ctx->screen_mtx[3][2] = 0.0f;
    ctx->screen_mtx[3][3] = 1.0f;

    /* Integer division / 2 rounding toward zero */
    half_w = ctx->screen_w;
    if (half_w < 0) {
        half_w++;
    }
    half_w >>= 1;

    ctx->screen_mtx[3][0] = 2048.0f - (f32)half_w + (f32)ctx->vp_x * ctx->aspect_x;

    half_h = ctx->screen_h;
    if (half_h < 0) {
        half_h++;
    }
    half_h >>= 1;

    ctx->screen_mtx[3][1] = 2048.0f - (f32)half_h + (f32)ctx->vp_y * ctx->aspect_y;
    ctx->screen_mtx[0][0] = ctx->aspect_x * ((f32)ctx->vp_w * ctx->scale_x);
    ctx->screen_mtx[1][1] = ctx->aspect_y * ((f32)ctx->vp_h * ctx->scale_y);

    /* 0x4B7FFFFF = 16777215.0f (24-bit GS Z range) */
    *(u32 *)&ctx->screen_mtx[2][2] = 0x4B7FFFFF;

    /* Initialize norm_mtx to identity */
    ctx->norm_mtx[0][0] = 1.0f;
    ctx->norm_mtx[0][1] = 0.0f;
    ctx->norm_mtx[0][2] = 0.0f;
    ctx->norm_mtx[0][3] = 0.0f;

    ctx->norm_mtx[1][0] = 0.0f;
    ctx->norm_mtx[1][1] = 1.0f;
    ctx->norm_mtx[1][2] = 0.0f;
    ctx->norm_mtx[1][3] = 0.0f;

    ctx->norm_mtx[2][0] = 0.0f;
    ctx->norm_mtx[2][1] = 0.0f;
    ctx->norm_mtx[2][2] = 1.0f;
    ctx->norm_mtx[2][3] = 0.0f;

    ctx->norm_mtx[3][0] = 0.0f;
    ctx->norm_mtx[3][1] = 0.0f;
    ctx->norm_mtx[3][2] = 0.0f;
    ctx->norm_mtx[3][3] = 1.0f;

    ctx->norm_mtx[0][0] = (ctx->aspect_x * ((f32)ctx->vp_w * ctx->scale_x)) / 1748.0f;
    ctx->norm_mtx[1][1] = (ctx->aspect_y * ((f32)ctx->vp_h * ctx->scale_y)) / 1748.0f;
    *(u32 *)&ctx->norm_mtx[2][2] = 0x3F800000;
}
