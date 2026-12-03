/* @orig func_001B0990 0x001B0990 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u8 fptoui(f32 val); /* func_001200A8 */
extern void text_set_font(u32 value); /* func_0012B370 */
extern void text_draw(f32 arg_f21, f32 arg_f20, const char *text); /* func_0012B3A0 */
extern void text_set_scale_xy(f32 a, f32 b); /* func_0012B880 */
extern f32 text_get_width(void *handle); /* func_0012B890 */
extern void text_set_flags(u32 mode); /* func_0012B8F0 */
extern void gfx_draw_quad_textured(f32 a, f32 b, f32 c, f32 d, f32 e, f32 f, f32 g, u32 h, u32 i); /* func_001AEE10 */

/*
 * Global variables / structures
 */
struct Context {
    u8 pad0[0x94];
    u8 colors[4];      /* 0x94 - 0x97 */
    u8 pad98[0x44];    /* 0x98 - 0xDB */
    u8 flags;          /* 0xDC */
    u8 padDD[0x1B];    /* 0xDD - 0xF7 */
    f32 unkF8;         /* 0xF8 */
    f32 unkFC;         /* 0xFC */
};

extern struct Context *g_text_manager; /* D_001E9AB0 */
extern f32 D_001ED0C0;
extern f32 D_001ED0C4;
extern f32 D_001ED0C8;
extern f32 D_001ED0CC;
extern void *D_001ECE64;

/*
 * func_001B0990
 * Updates visual/HUD context parameters, converts float RGBA to 8-bit,
 * and sets up transformed viewport/overlay rendering.
 */
void hud_draw_banner_text(void)
{
    struct Context *ctx;
    f32 val;
    f32 temp;

    ctx = g_text_manager;
    ctx->flags = 0x12;

    ctx->colors[0] = fptoui(D_001ED0C0 * 255.0f);
    ctx->colors[1] = fptoui(D_001ED0C4 * 255.0f);
    ctx->colors[2] = fptoui(D_001ED0C8 * 255.0f);
    ctx->colors[3] = fptoui(D_001ED0CC * 255.0f);

    text_set_font(0);
    text_set_scale_xy(0.8f, 0.8f);

    *(u32 *)&ctx->unkF8 = 0x3B83126Fu; /* exact bits (0.004f) */
    *(u32 *)&ctx->unkFC = 0x3BA3D70Au; /* exact bits (0.005f) */

    text_set_flags(0x10002);

    val = text_get_width(D_001ECE64);
    temp = (1.0f - val * 0.5f) - 0.05f;

    text_draw(temp, 0.925000012f, (const char *)D_001ECE64);
    text_set_scale_xy(1.0f, 1.0f);
    text_set_flags(0);

    gfx_draw_quad_textured(0.9f, (temp - 0.125f) * 512.0f, 350.0f, 0.0f, 0.0f, 128.0f, 64.0f, 0x80, 0x80);
}
