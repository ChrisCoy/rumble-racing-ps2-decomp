/* @orig func_001CAA30 0x001CAA30 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void prim_get_viewport(u32 *out0, u32 *out1, u32 *out2, u32 *out3);
extern void prim_set_viewport(s32 a0, s32 a1, s32 a2, s32 a3);
extern void gs_ot_select_layer(s32 a0);
extern void gs_ot_set_mode(s32 a0, f32 f12);
extern void minimap_draw_track_outline(void);
extern void minimap_draw_rect_quads(void *ptr);
extern void minimap_draw_car_markers(void *ptr);

extern u8 D_001ED9F0[]; /* -0x3d00($gp) */

typedef struct ViewportRect {
    f32 x;
    f32 y;
    f32 w;
    f32 h;
} ViewportRect;

typedef struct ViewportItem {
    u32 active;
    u8 pad4[0xC];
    ViewportRect rect;
    u8 pad20[0x180 - 0x20];
} ViewportItem;

/*
 * func_001CAA30
 *
 * Backs up current clipping / viewport state, scales the item's floating-point
 * bounds by (512.0, 448.0, 512.0, 448.0), configures the screen viewport and
 * render states, renders item sub-components via 0x1C92B0 / 0x1C9A50 / 0x1C9B80,
 * and restores the original viewport state.
 */
void minimap_render_player(s32 index)
{
    ViewportItem *base = *(ViewportItem **)&D_001ED9F0;

    if (base->active != 0) {
        /* index * 800 bytes = (index * 5 * 5 * 32) */
        ViewportItem *item = (ViewportItem *)((u8 *)base + index * 800);
        ViewportRect *rect = &item->rect;
        u32 saved0, saved1, saved2, saved3;

        prim_get_viewport(&saved0, &saved1, &saved2, &saved3);

        prim_set_viewport(
            (s32)(rect->x * 512.0f),
            (s32)(rect->y * 448.0f),
            (s32)(rect->w * 512.0f),
            (s32)(rect->h * 448.0f)
        );

        gs_ot_select_layer(1);
        gs_ot_set_mode(2, 0.0f);

        minimap_draw_track_outline();
        minimap_draw_rect_quads(rect);
        minimap_draw_car_markers(rect);

        prim_set_viewport(saved0, saved1, saved2, saved3);
    }
}
