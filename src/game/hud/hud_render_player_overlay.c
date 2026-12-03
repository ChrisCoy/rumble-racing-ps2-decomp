/* @orig func_001B1160 0x001B1160 */
#include "ps2types.h"

/*
 * Callee prototypes
 */
extern void text_set_clip_rect(u32 a0, u32 a1, u32 a2, u32 a3);
extern u8 fptoui(f32 a0);
extern void text_set_immediate_mode(u32 a0);
extern void text_set_advance_scale(f32 a0);
extern void text_set_flags(u32 value);
extern void prim_set_viewport(u32 a0, u32 a1, u32 a2, u32 a3);
extern void hud_draw_player_alerts(f32 yOffset, s32 carIndex);
extern void hud_draw_banner_text(s32 a0);
extern void hud_draw_start_countdown(f32 a0);

/*
 * Global variables / arrays
 */
extern s32 D_001F22C0;
extern f32 D_001ECFA0;
extern f32 D_001ECFA4;
extern f32 D_001ECFA8;
extern f32 D_001ECFAC;
extern f32 D_001ECF90;
extern f32 D_001ECF94;
extern f32 D_001ECF98;
extern f32 D_001ECF9C;
extern f32 D_001ECFB0;
extern f32 D_001ECFB4;
extern f32 D_001ECFB8;
extern f32 D_001ECFBC;
extern u8 *D_001F1CA0[];
extern s32 D_001F21D0;
extern u8 *D_001F22A0;
extern u8 D_001F21BF;
extern s32 D_001F22B8;
extern s8 D_001F2145;
extern u8 *g_text_manager;
extern s32 D_001F2270;
extern u8 *D_001F2280[];

/*
 * Updates HUD/lighting pulsation timers and colors, and renders racer state overlays.
 */
void hud_render_player_overlay(s32 player_idx)
{
    s32 rem;
    f32 t;
    u8 *player;
    u8 mode;
    f32 alpha;
    u8 submode;
    u8 *dst;
    s32 i;

    rem = D_001F22C0 % 1200;
    if (rem < 600) {
        t = (f32)rem;
    } else {
        t = (f32)(1200 - rem);
    }

    /* original rounding order: 0.35*base + (((0.65*base) * t) * (1/600)) */
    D_001ECF90 = (0.35f * D_001ECFA0) + (0.0016666667f * ((0.65f * D_001ECFA0) * t));
    D_001ECF94 = (0.35f * D_001ECFA4) + (0.0016666667f * ((0.65f * D_001ECFA4) * t));
    D_001ECF98 = (0.35f * D_001ECFA8) + (0.0016666667f * ((0.65f * D_001ECFA8) * t));
    D_001ECF9C = D_001ECFAC;

    player = D_001F1CA0[player_idx * 5];
    mode = player[0xC6];

    if (mode == 1 || mode == 7) {
        if (D_001F21D0 == 0) {
            hud_draw_banner_text(player_idx);
            return;
        }

        if (mode == 1) {
            submode = *(u8 *)(*(u32 *)(player + 0x158) + 1);
        } else {
            submode = *(u8 *)(*(u32 *)(D_001F22A0 + 0x158) + 1);
        }

        if (D_001F21BF == 0 || player_idx == 0) {
            alpha = 0.039999999f;
        } else {
            alpha = 0.51000000f;
        }

        prim_set_viewport(0, 0, 0x200, 0x1C0);
        text_set_clip_rect(0, 0, 0x200, 0x1C0);
        text_set_immediate_mode(1);
        text_set_advance_scale(1.0f);

        if (player[0xC6] == 1) {
            hud_draw_player_alerts(alpha, player_idx);
        }

        if (D_001F22B8 < 0x12C0 && D_001F2145 < 0) {
            hud_draw_start_countdown(alpha);
        }

        text_set_flags(0);

        dst = g_text_manager;
        dst[0xDC] = 0x12;

        dst[0x94] = fptoui(D_001ECFB0 * 255.0f);
        dst[0x95] = fptoui(D_001ECFB4 * 255.0f);
        dst[0x96] = fptoui(D_001ECFB8 * 255.0f);
        dst[0x97] = fptoui(D_001ECFBC * 255.0f);

        if (*(s32 *)(player + 0x10C) == 0) {
            for (i = 0; i < D_001F2270; i++) {
                u8 *other = D_001F2280[i];
                if (other != player && player[0xC8] == other[0xC8]) {
                    break;
                }
            }
        }
    }
}
