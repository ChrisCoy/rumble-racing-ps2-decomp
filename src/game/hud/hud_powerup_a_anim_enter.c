/* @orig func_001D2D70 0x001D2D70 */
#include "ps2types.h"

/*
 * func_001D2D70
 *
 * Computes 2D texture coordinates / offset coordinates from a 2D grid index
 * based on an element index from param_1, divides param_3 by a row width,
 * computes quotient (row) and remainder (col), performs scale/offset math (madd.s),
 * stores into multiple global coordinate buffers, then tail-calls func_001D2910.
 */

extern void hud_sprite_enqueue_tweens(u32 param_1, u8 *ptr, s32 count); /* func_001D2910 */

extern f32 D_001EDB60[];
extern f32 D_001EDB64[];
extern f32 D_001EDB68[];
extern f32 D_001EDB6C[];
extern f32 D_001EDB70[];
extern f32 D_001EDB74[];
extern f32 D_001EDB78[];
extern f32 D_001EDC1C[];

extern f32 D_001EE708;
extern f32 D_001EE700;
extern f32 D_001EE658;
extern f32 D_001EE650;
extern f32 D_001EE5A8;
extern f32 D_001EE5A0;

extern f32 D_001EE70C;
extern f32 D_001EE704;
extern f32 D_001EE65C;
extern f32 D_001EE654;
extern f32 D_001EE5AC;
extern f32 D_001EE5A4;

extern u8 D_001EE520[];

void hud_powerup_a_anim_enter(u8 *param_1, u32 value, s32 param_3)
{
    u32 offset = (u32)param_1[0xC46] * 0x100;
    f32 *p_c480 = (f32 *)((u8 *)D_001EDB70 + offset);
    f32 *p_c478 = (f32 *)((u8 *)D_001EDB68 + offset);
    f32 *p_c52c = (f32 *)((u8 *)D_001EDC1C + offset);
    f32 *p_c484 = (f32 *)((u8 *)D_001EDB74 + offset);
    f32 *p_c470 = (f32 *)((u8 *)D_001EDB60 + offset);
    f32 *p_c47c = (f32 *)((u8 *)D_001EDB6C + offset);
    f32 *p_c488 = (f32 *)((u8 *)D_001EDB78 + offset);
    f32 *p_c474 = (f32 *)((u8 *)D_001EDB64 + offset);

    s32 divisor = (s32)*p_c480;
    s32 quotient = param_3 / divisor;
    s32 remainder = param_3 % divisor;

    f32 f_quot = (f32)quotient;
    f32 f_rem = (f32)remainder;
    f32 scale = *p_c52c;

    /*
     * Note: 0x4604281a is madd.s $f1, $f4, $f5, $f2 -> $f1 = $f4 * $f5 + $f1 (or similar)
     * Followed by mul.s with f6 (*p_c52c) and add.s with f0 (*p_c470).
     */
    f32 res1 = *p_c470 + scale * (f_rem * *p_c478 + f_quot * *p_c484);

    D_001EE708 = res1;
    D_001EE700 = res1;
    D_001EE658 = res1;
    D_001EE650 = res1;
    D_001EE5A8 = res1;
    D_001EE5A0 = res1;

    f32 res2 = *p_c474 + scale * (f_rem * *p_c47c + f_quot * *p_c488);

    D_001EE70C = res2;
    D_001EE704 = res2;
    D_001EE65C = res2;
    D_001EE654 = res2;
    D_001EE5AC = res2;
    D_001EE5A4 = res2;

    hud_sprite_enqueue_tweens(value, D_001EE520, 3);
}
