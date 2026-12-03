/* @orig func_001A5E20 0x001A5E20 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void ui_sprite_set_color(f32 r, f32 g, f32 b, f32 a);
extern void ui_draw_sprite_quad(f32 x0, f32 y0, f32 x1, f32 y1, f32 z, s32 layer);

/*
 * Global pointer reference
 */
extern u8* D_0000120C;

/*
 * func_001A5E20:
 * Renders a clipped / faded UI rectangle with horizontal gradient alpha or color,
 * clamping coordinates and calculating fade factors based on boundaries.
 */
void frontend_draw_car_thumb_clipped(s32 layer, s32 unused_a1, s32 x, s32 y, s32 unused_t0, s32 clip_enable) {
    volatile u8 frame_pad[0x30];   /* GCC frame -> original size: callees read stale stack at fixed depth */
    s32 total_width;
    s32 height;
    s32 min_x;
    s32 max_x;
    s32 end_x;
    s32 visible_width;
    s32 right_x;
    f32 factor_left;
    f32 factor_right;

    frame_pad[0] = 0;
    layer = (s8)layer;   /* 001A5E34: dsll32/dsra32 by 0x18 - the original only uses the sign-extended low byte */
    if (layer < 0) {
        return;
    }

    factor_left = 1.0f;
    factor_right = 1.0f;

    if (D_0000120C[0x461] == 1) {
        total_width = 0x67;
        height = 0x40;
        min_x = 0x82;
        max_x = 0x1BF;
    } else {
        total_width = 0x57;
        height = 0x36;
        min_x = 0xAE;
        max_x = 0x1BB;
    }

    end_x = x + total_width;

    if ((max_x < end_x) && (clip_enable != 0)) {
        visible_width = total_width - (end_x - max_x);
    } else {
        visible_width = total_width;
        if ((x < min_x) && (clip_enable != 0)) {
            visible_width = total_width - (min_x - x);
            x = min_x;
        }
    }

    right_x = x + visible_width;

    if (total_width < (max_x - right_x)) {
        if ((x - min_x) <= total_width) {
            factor_left = (f32)(x - min_x) / (f32)total_width;
            if (factor_left < 0.0f) {
                factor_left = 0.0f;
            } else if (factor_left > 1.0f) {
                factor_left = 1.0f;
            }

            factor_right = (f32)(end_x - min_x) / (f32)total_width;
            if (factor_right < 0.0f) {
                factor_right = 0.0f;
            } else if (factor_right > 1.0f) {
                factor_right = 1.0f;
            }
        }
    } else {
        factor_left = (f32)(max_x - x) / (f32)total_width;
        if (factor_left < 0.0f) {
            factor_left = 0.0f;
        } else if (factor_left > 1.0f) {
            factor_left = 1.0f;
        }

        factor_right = (f32)(max_x - end_x) / (f32)total_width;
        if (factor_right < 0.0f) {
            factor_right = 0.0f;
        } else if (factor_right > 1.0f) {
            factor_right = 1.0f;
        }
    }

    ui_sprite_set_color(factor_left, factor_right, factor_right, factor_left);
    ui_draw_sprite_quad((f32)x, (f32)y, (f32)right_x, (f32)(y + height), 0.0f, layer);
    ui_sprite_set_color(1.0f, 1.0f, 1.0f, 1.0f);
}
