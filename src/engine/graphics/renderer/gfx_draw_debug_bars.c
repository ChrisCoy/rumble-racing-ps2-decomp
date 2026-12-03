/* @orig func_00153850 0x00153850 */
#include "ps2types.h"

/*
 * Struct representing an entry in the global table starting at offset 0x130 from $gp.
 * Each entry is 0x20 (32) bytes in size:
 *   +0x00: f32 val_130
 *   +0x04: f32 val_134
 *   +0x08: s32 val_138 (flag/mode)
 *   +0x0C: s32 x / val_13c
 *   +0x10: s32 y / val_140
 *   +0x14: s32 w / val_144
 *   +0x18: s32 h / val_148
 *   +0x1C: u8 r
 *   +0x1D: u8 g
 *   +0x1E: u8 b
 *   +0x1F: u8 pad
 */
struct Entry {
    f32 f0;
    f32 f1;
    s32 mode;
    s32 x;
    s32 y;
    s32 w;
    s32 h;
    u8 r;
    u8 g;
    u8 b;
    u8 pad;
};

#define D_00120 (*(s32 *)(ps2_gp + 0x120))
#define D_00130 ((struct Entry *)(ps2_gp + 0x130))

extern void gfx_draw_screen_quad(u32 r, u32 g, u32 b, s32 a3, s32 t0, s32 t1, s32 t2, s32 sp10);

/*
 * func_00153850:
 * Processes an array of graphical/UI elements (size D_00120), calculating
 * scaled dimensions and drawing bounding box outlines / fill bars via func_00153580.
 * Clears the count (D_00120) to zero upon completion.
 */
void gfx_draw_debug_bars(void) {
    s32 i;
    for (i = 0; i < D_00120; i++) {
        f32 abs_val = D_00130[i].f0;
        if (abs_val < 0.0f) {
            abs_val = -abs_val;
        }

        s32 half_h = D_00130[i].h / 2;
        s32 scaled = (s32)(((f32)half_h * abs_val) / D_00130[i].f1);

        if (half_h < scaled) {
            scaled = half_h;
        }

        if (D_00130[i].mode != 0) {
            s32 center = D_00130[i].x + (D_00130[i].h / 2);

            gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                          D_00130[i].x, D_00130[i].y, D_00130[i].h, 2, 0);

            gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                          D_00130[i].x, D_00130[i].y + D_00130[i].w - 2, D_00130[i].h, 2, 0);

            gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                          D_00130[i].x, D_00130[i].y, 2, D_00130[i].w, 0);

            gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                          D_00130[i].x + D_00130[i].h - 2, D_00130[i].y, 2, D_00130[i].w, 0);

            if (D_00130[i].f0 > 0.0f) {
                gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                              center - scaled, D_00130[i].y, scaled, D_00130[i].w, 0);
            } else {
                gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                              center, D_00130[i].y, scaled, D_00130[i].w, 0);
            }
        } else {
            s32 center = D_00130[i].y + (D_00130[i].h / 2);

            gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                          D_00130[i].x, D_00130[i].y, D_00130[i].w, 2, 0);

            gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                          D_00130[i].x, D_00130[i].y + D_00130[i].h - 2, D_00130[i].w, 2, 0);

            gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                          D_00130[i].x, D_00130[i].y, 2, D_00130[i].h, 0);

            gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                          D_00130[i].x + D_00130[i].h - 2, D_00130[i].y, 2, D_00130[i].w, 0);

            if (D_00130[i].f0 > 0.0f) {
                gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                              D_00130[i].x, center - scaled, D_00130[i].w, scaled, 0);
            } else {
                gfx_draw_screen_quad(D_00130[i].r, D_00130[i].g, D_00130[i].b,
                              D_00130[i].x, center, D_00130[i].w, scaled, 0);
            }
        }
    }

    D_00120 = 0;
}
