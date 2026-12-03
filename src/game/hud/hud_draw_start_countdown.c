/* @orig func_001B0B90 0x001B0B90 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/*
 * func_001B0B90
 *
 * Renders / updates a visual element (likely an HUD/GUI flash or overlay effect),
 * interpolating alpha and scale over time based on a periodic counter at D_001F22B8,
 * selecting one of four color/texture configurations depending on the counter phase,
 * and calling font/draw helpers to display it.
 */

/* Callee declarations */
extern u8 fptoui(f32 value);
extern void stream_voice_enqueue(s32 a0, u32 a1, s32 a2); /* func_00125200 */
extern s32 ctos_get_bucket_first(s32 a0); /* func_00125CF0 */
extern s32 math_rand_next_a(void);
extern void text_set_font(u32 value);
extern void text_draw(f32 a0, f32 a1, const char *text);
extern void text_set_scale_xy(f32 scaleX, f32 scaleY);
extern void text_set_flags(u32 value);

/* Global / data references */
extern s32 D_001F22B8;   /* 0x0bc8($gp) */
extern u32 D_001F22A0;   /* 0x0bb0($gp) */
extern s32 *D_001F21C0;  /* 0x0ad0($gp) */
extern u8 D_001F21BF;    /* 0x0acf($gp) */
extern TextManager *g_text_manager;   /* -0x7c40($gp) */
extern const char *D_001ECE68; /* -0x4888($gp) */

extern f32 D_001ECFB0[3]; /* -0x4740($gp) */
extern f32 D_001ECFF0[3]; /* -0x4700($gp) */
extern f32 D_001ED020[3]; /* -0x46d0($gp) */
extern f32 D_001ECFC0[3]; /* -0x4730($gp) */

extern char D_001E938C[];
extern char D_001E9390[];
extern char D_001E9394[];

void hud_draw_start_countdown(f32 param_1) {
    f32 fAlpha;
    f32 fScale;
    f32 fOffset;
    f32 colorR, colorG, colorB;
    const char *text;
    s32 rem;

    /* First interpolation: alpha */
    rem = 0x4b0 - (D_001F22B8 % 0x4b0);
    fAlpha = ((f32)rem * 0.5f) * 0.00083333335f; /* 0x3a5a740e: ~1/1200 */
    if (fAlpha < 0.01f) {
        fAlpha = 0.01f;
    } else if (fAlpha > 1.0f) {
        fAlpha = 1.0f;
    }

    /* Second interpolation: scale */
    rem = 0x4b0 - (D_001F22B8 % 0x4b0);
    fScale = (4.0f * (f32)rem) * 0.00083333335f;
    if (fScale < 0.05f) {
        fScale = 0.05f;
    } else if (fScale > 4.0f) {
        fScale = 4.0f;
    }

    fOffset = 0.05f * fScale;

    if (D_001F22B8 < 0x4b0) {
        colorR = D_001ECFB0[0];
        colorG = D_001ECFB0[1];
        colorB = D_001ECFB0[2];
        text = D_001E938C;
    } else if (D_001F22B8 < 0x960) {
        colorR = D_001ECFF0[0];
        colorG = D_001ECFF0[1];
        colorB = D_001ECFF0[2];
        text = D_001E9390;
    } else if (D_001F22B8 < 0xe10) {
        if (D_001F22A0 != 0 && D_001F22B8 > 3000 && D_001F21C0[13] >= 0) {
            s32 handle = ctos_get_bucket_first(0x46);
            if (handle >= 0) {
                s32 r = math_rand_next_a();
                stream_voice_enqueue(handle + (r & 3), D_001F22A0, 1);
            }
        }
        colorR = D_001ED020[0];
        colorG = D_001ED020[1];
        colorB = D_001ED020[2];
        text = D_001E9394;
    } else {
        colorR = D_001ECFC0[0];
        colorG = D_001ECFC0[1];
        colorB = D_001ECFC0[2];
        text = D_001ECE68;
    }

    g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;

    TEXT_COLOR_BYTE(g_text_manager, 0) = fptoui(colorR * 255.0f);
    TEXT_COLOR_BYTE(g_text_manager, 1) = fptoui(colorG * 255.0f);
    TEXT_COLOR_BYTE(g_text_manager, 2) = fptoui(colorB * 255.0f);
    TEXT_COLOR_BYTE(g_text_manager, 3) = fptoui(fAlpha * 255.0f);

    text_set_scale_xy(fScale, fScale);
    text_set_font(2);
    text_set_flags(2);

    if (D_001F21BF != 0) {
        text_draw(0.5f, (param_1 + 0.25f) - fOffset, text);
    } else {
        text_draw(0.5f, (param_1 + 0.4f) - fOffset, text);
    }

    text_set_scale_xy(1.0f, 1.0f);
}
