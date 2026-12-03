/* @orig func_001D3250 0x001D3250 */
#include "ps2types.h"

/*
 * func_001D3250
 * Computes 2D texture/grid coordinate offsets and transforms based on an indexed struct,
 * updates global bounding/coordinate values, sets up arguments, and tail-calls func_001D2910.
 */

extern void hud_sprite_enqueue_tweens(s32 a0, void *a1, s32 a2);

extern f32 D_001EDC1C;
extern f32 D_001EDB70;
extern f32 D_001EDB8C;
extern f32 D_001EDB7C;
extern f32 D_001EDB60;
extern f32 D_001EDB74;
extern f32 D_001EDB68;
extern f32 D_001EDB80;
extern f32 D_001EDB90;
extern f32 D_001EDB84;
extern f32 D_001EDB94;
extern f32 D_001EDB88;
extern f32 D_001EDB64;
extern f32 D_001EDB78;
extern f32 D_001EDB6C;

extern f32 D_001EEA70;
extern f32 D_001EEA74;
extern f32 D_001EEA78;
extern f32 D_001EEA7C;

extern f32 D_001EEB20;
extern f32 D_001EEB24;
extern f32 D_001EEB28;
extern f32 D_001EEB2C;

extern u8 D_001EE9F0[];

void hud_powerup_a_to_b_anim(u8 *ptr, s32 arg1, s32 arg2, s32 arg3) {
    u32 offset = (u32)ptr[0xC46] << 8;

    f32 scale = *(f32 *)((u8 *)&D_001EDC1C + offset);

    s32 div_w = (s32)*(f32 *)((u8 *)&D_001EDB70 + offset);
    s32 div_h = (s32)*(f32 *)((u8 *)&D_001EDB8C + offset);

    f32 q_x = (f32)(arg2 / div_w);
    f32 r_x = (f32)(arg2 % div_w);

    f32 q_y = (f32)(arg3 / div_h);
    f32 r_y = (f32)(arg3 % div_h);

    f32 y0 = *(f32 *)((u8 *)&D_001EDB7C + offset) + scale * (q_y * *(f32 *)((u8 *)&D_001EDB90 + offset) + r_y * *(f32 *)((u8 *)&D_001EDB84 + offset));
    f32 x0 = *(f32 *)((u8 *)&D_001EDB60 + offset) + scale * (q_x * *(f32 *)((u8 *)&D_001EDB74 + offset) + r_x * *(f32 *)((u8 *)&D_001EDB68 + offset));
    f32 y1 = *(f32 *)((u8 *)&D_001EDB80 + offset) + scale * (q_y * *(f32 *)((u8 *)&D_001EDB94 + offset) + r_y * *(f32 *)((u8 *)&D_001EDB88 + offset));
    f32 x1 = *(f32 *)((u8 *)&D_001EDB64 + offset) + scale * (q_x * *(f32 *)((u8 *)&D_001EDB78 + offset) + r_x * *(f32 *)((u8 *)&D_001EDB6C + offset));

    D_001EEA70 = x0;
    D_001EEA74 = x1;
    D_001EEA78 = y0;
    D_001EEA7C = y1;

    D_001EEB20 = y0;
    D_001EEB28 = y0;
    D_001EEB24 = y1;
    D_001EEB2C = y1;

    hud_sprite_enqueue_tweens(arg1, D_001EE9F0, 2);
}
