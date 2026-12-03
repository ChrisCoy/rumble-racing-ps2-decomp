/* @orig func_001B44B0 0x001B44B0 */
#include "ps2types.h"

/*
 * Decoded instructions note:
 * The prologue and epilogue use 64-bit / 128-bit store/load pattern:
 * 001B44B4: sd $ra, 0x10($sp)
 * 001B44B8: sd $s0, 0x0($sp)
 * (disassembled oddly as addu.qb / ext in raw output due to tool decoding)
 * And similarly ld $ra, 0x10($sp); ld $s0, 0x0($sp).
 *
 * Target global pointer:
 * -0x4610($gp) -> D_001ED0E0
 *
 * Arguments and calls:
 * D_001ED0E0 points to an object/context.
 * Offsets used:
 *   +0x47c: handle / pointer passed as $a0 to all four helper functions
 *   +0x500: stores width / param_1 (s32)
 *   +0x504: stores height / param_2 (s32)
 *
 * Float constants:
 *   0x3ea0d97c = 0.31415927f (PI / 10)
 *   0x3f800000 = 1.0f
 *
 * Every call passes $a1 = 0 (move $a1,$zero) as an 'update' flag.
 * Calls:
 * 1. func_00155500(ctx->field_47c, 0.31415927f);  [$a0, $f12]
 * 2. func_00155760(ctx->field_47c, (f32)w, (f32)h, 1.0f, 1.0f); [$a0, $f12, $f13, $f14, $f15]
 * 3. func_001555F0(ctx->field_47c, 0.0f, 0.0f, (f32)w, (f32)h); [$a0, $f12, $f13, $f14, $f15]
 * 4. func_00155700(ctx->field_47c, (f32)(w / h), 1.0f);          [$a0, $f12, $f13]
 */

struct RenderContext {
    u8 pad_000[0x47c];
    void *target;       /* 0x47c */
    u8 pad_480[0x500 - 0x480];
    s32 width;          /* 0x500 */
    s32 height;         /* 0x504 */
};

extern struct RenderContext *D_001ED0E0;

extern void camera_set_fov(void *target, s32 update, f32 aspect_or_fov); /* func_00155500 */
extern void camera_set_viewport(void *target, s32 update, f32 x0, f32 y0, f32 x1, f32 y1); /* func_001555F0 */
extern void camera_set_pixel_aspect(void *target, s32 update, f32 aspect, f32 scale); /* func_00155700 */
extern void camera_set_screen(void *target, s32 update, f32 width, f32 height, f32 scale_x, f32 scale_y); /* func_00155760 */

/* Configures projection / viewport dimensions and aspect ratio */
void dyn_shadow_set_cam_res(s32 width, s32 height)
{
    struct RenderContext *ctx = D_001ED0E0;
    f32 f_w;
    f32 f_h;

    ctx->width = width;
    ctx->height = height;

    /* 0x3ea0d97c is 0.31415927f (PI / 10) */
    camera_set_fov(ctx->target, 0, 0.31415927f);

    f_w = (f32)ctx->width;
    f_h = (f32)ctx->height;
    camera_set_screen(ctx->target, 0, f_w, f_h, 1.0f, 1.0f);

    f_w = (f32)ctx->width;
    f_h = (f32)ctx->height;
    camera_set_viewport(ctx->target, 0, 0.0f, 0.0f, f_w, f_h);

    camera_set_pixel_aspect(ctx->target, 0, (f32)(ctx->width / ctx->height), 1.0f);
}
