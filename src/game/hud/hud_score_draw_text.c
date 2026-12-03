/* @orig func_001D0AE0 0x001D0AE0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void fx_wave_set_tint(void *param_1);
extern void hud_draw_shadowed_text(f32 x, f32 y, f32 scale, const char *text, u8 mode, u32 color_idx);

/*
 * Table / Global referenced via $gp offset
 * gp0xffffc550 is an array of structures or float vectors indexed by u8 * 0x100 (256 bytes per entry).
 * Entry layout:
 *   +0x00: f32 x (gp - 0x3ab0)
 *   +0x04: f32 y (gp - 0x3aac)
 *   +0x08: f32 z (gp - 0x3aa8)
 */
struct TableEntry {
    f32 x;
    f32 y;
    f32 scale;
    u8 pad[0x100 - 12];
};

extern struct TableEntry D_0000C550[];

/*
 * func_001D0AE0:
 * Calls func_001D7630 with pointer to obj + 0xb90.
 * Retrieves table entry based on index at obj + 0xc46.
 * Multiplies float at obj + 0xb84 by table entry scale.
 * Calls func_001D67A0 with (x, y, scale * obj_float, 8, 5).
 */
void hud_score_draw_text(u8 *obj, const char *text)
{
    u8 index;
    f32 objVal;
    struct TableEntry *entry;

    fx_wave_set_tint(obj + 0xb90);

    index = obj[0xc46];
    entry = &D_0000C550[index];
    objVal = *(f32 *)(obj + 0xb84);

    hud_draw_shadowed_text(entry->x, entry->y, objVal * entry->scale, text, 8, 5);
}
