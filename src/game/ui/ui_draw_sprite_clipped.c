/* @orig func_001A6120 0x001A6120 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void ui_sprite_set_color(f32, f32, f32, f32);
extern void ui_draw_sprite_quad(f32, f32, f32, f32, f32, s32);

/* Global / external references */
extern s16 *D_001F28FC;

/*
 * Renders / positions a clamped UI or HUD element, computing alpha / fade gradients
 * based on screen boundary limits, and resets the color/alpha states afterwards.
 */
void ui_draw_sprite_clipped(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4)
{
    volatile u8 frame_pad[0x30];   /* GCC frame -> original size: callees read stale stack at fixed depth */
    s32 limitMax;
    s32 limitMin;
    s32 x;
    s32 width;
    s32 hOffset;
    f32 f12;
    f32 f13;
    f32 f14;
    f32 f15;

    frame_pad[0] = 0;
    limitMax = 0x140;
    limitMin = 0;

    if (arg0 < 0) {
        return;
    }

    f12 = 1.0f;
    f13 = 1.0f;

    if (*D_001F28FC == 0x514 || *D_001F28FC == 0x384) {
        limitMin = 0x4E;
        limitMax = 0x1AF;
    }

    x = arg1;
    if (limitMax < arg1 + 0x73) {
        if (limitMax < arg1) {
            width = 0;
        } else {
            width = (arg1 + 0x73) - limitMax;
            width = 0x73 - width;
        }

        hOffset = (arg4 == 1) ? 8 : 0;
        hOffset += 0x48;
    } else if (arg1 < limitMin) {
        if (1 < limitMin) {
            width = 0x73;
        } else {
            width = 0x73;
        }
        width = width - (limitMin - arg1);

        hOffset = (arg4 == 1) ? 8 : 0;
        hOffset += 0x48;
        x = limitMin;
    } else {
        width = 0x73;
        hOffset = (arg4 == 1) ? 8 : 0;
        hOffset += 0x48;
    }

    if ((limitMax - (x + width)) < 0x74) {
        f12 = (f32)(limitMax - x) / 115.0f;
        if (f12 < 0.0f) {
            f12 = 0.0f;
        } else if (!(f12 <= 1.0f)) {
            f12 = 1.0f;
        }

        f13 = (f32)(limitMax - (arg1 + 0x73)) / 115.0f;
        if (f13 < 0.0f) {
            f13 = 0.0f;
        } else if (!(f13 <= 1.0f)) {
            f13 = 1.0f;
        }

        f14 = f13;
    } else {
        if ((x - limitMin) < 0x74) {
            f12 = (f32)(x - limitMin) / 115.0f;
            if (f12 < 0.0f) {
                f12 = 0.0f;
            } else if (!(f12 <= 1.0f)) {
                f12 = 1.0f;
            }

            f13 = (f32)((arg1 + 0x73) - limitMin) / 115.0f;
            if (f13 < 0.0f) {
                f13 = 0.0f;
            } else if (!(f13 <= 1.0f)) {
                f13 = 1.0f;
            }
        }
        f14 = f13;
    }

    f15 = f12;
    ui_sprite_set_color(f12, f13, f14, f15);

    ui_draw_sprite_quad((f32)x, (f32)arg2, (f32)(x + width), (f32)(arg2 + hOffset), 0.0f, arg0);

    ui_sprite_set_color(1.0f, 1.0f, 1.0f, 1.0f);
}
