/* @orig func_001D3030 0x001D3030 */
#include "ps2types.h"

/*
 * func_001D3030 - Updates sprite/particle or track animation state and tail-calls func_001D2910.
 *
 * Calculates 2D/coordinate offsets based on param_3 (time/frame index) divided and modulo'd
 * by a period value fetched from a table indexed by param_1->field_0xC46 * 0x100.
 */

extern void hud_sprite_enqueue_tweens(u32 param_1, u8 *ptr, s32 count);

extern f32 D_001EDB7C[];
extern f32 D_001EDB80[];
extern f32 D_001EDB84[];
extern f32 D_001EDB88[];
extern f32 D_001EDB8C[];
extern f32 D_001EDB90[];
extern f32 D_001EDB94[];
extern f32 D_001EDC14[];
extern f32 D_001EDC18[];
extern f32 D_001EDC1C[];
extern f32 D_001EDC38[];
extern f32 D_001EDC3C[];

extern f32 D_001EEE90;
extern f32 D_001EEE94;
extern f32 D_001EEE98;
extern f32 D_001EEE9C;
extern u8 D_001EEE10[];

void hud_powerup_b_anim_enter(u8 *obj, s32 arg1, s32 arg2, s32 step)
{
    u32 idx = (u32)obj[0xc46] * 0x100;
    f32 period_f = *(f32 *)((u8 *)D_001EDB8C + idx);
    s32 period = (s32)period_f;
    /* original divides $a2 (arg2), not $a3 */
    s32 div_val = arg2 / period;
    s32 mod_val = arg2 % period;
    f32 f_div = (f32)div_val;
    f32 f_mod = (f32)mod_val;

    f32 scale = *(f32 *)((u8 *)D_001EDC1C + idx);

    D_001EEE90 = *(f32 *)((u8 *)D_001EDC38 + idx) + *(f32 *)((u8 *)D_001EDC14 + idx);
    D_001EEE94 = *(f32 *)((u8 *)D_001EDC3C + idx) + *(f32 *)((u8 *)D_001EDC18 + idx);

    D_001EEE98 = *(f32 *)((u8 *)D_001EDB7C + idx) +
                 scale * (f_div * *(f32 *)((u8 *)D_001EDB90 + idx) +
                          f_mod * *(f32 *)((u8 *)D_001EDB84 + idx));

    D_001EEE9C = *(f32 *)((u8 *)D_001EDB80 + idx) +
                 scale * (f_div * *(f32 *)((u8 *)D_001EDB94 + idx) +
                          f_mod * *(f32 *)((u8 *)D_001EDB88 + idx));

    hud_sprite_enqueue_tweens((u32)arg1, D_001EEE10, 1);
}
