/* @orig func_001D1C60 0x001D1C60 */
#include "ps2types.h"

/*
 * func_001D1C60: Checks car / entity state flags and counter, then triggers
 * an audio / effect playback call (func_001D67A0) with sound parameters
 * loaded from a global table based on state index.
 */

/* Callee declarations */
extern s32 hud_get_player_mode(void *obj);
extern void hud_draw_shadowed_text(f32 param_4, f32 param_5, f32 param_6, u8 *param_1, s32 param_2, s32 param_3);

/* Global GP-relative data tables */
/* 0x2783c450: gp - 0x3bb0 -> array of u32 flags indexed by byte at obj + 0xc47 */
extern u32 D_001D8450[]; /* &gp - 0x3bb0 */

/*
 * Float parameters table indexed by (byte at obj + 0xc46) * 0x100:
 * gp - 0x3b04: f12 (param 1st float)
 * gp - 0x3b00: f13 (param 2nd float)
 * gp - 0x3afc: f14 (param 3rd float)
 */
extern u8 D_001D84FC[];

void hud_draw_player_name(u8 *obj)
{
    u8 idx = obj[0xc47];

    if ((GP32(-0x3bb0 + idx * 4) & 0x20) != 0) {
        if ((u8)hud_get_player_mode(obj) < 3) {
            u32 offset = (u32)obj[0xc46] << 8;
            f32 f12 = GPF32(-0x3b04 + (s32)offset);
            f32 f13 = GPF32(-0x3b00 + (s32)offset);
            f32 f14 = GPF32(-0x3afc + (s32)offset);
            s32 a2 = (obj[0xc88] != 0) ? 1 : 0;

            hud_draw_shadowed_text( f12, f13, f14, obj + 0xc94, 6, a2);
        }
    }
}
