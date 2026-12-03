/* @orig func_001D2F50 0x001D2F50 */
#include "ps2types.h"

/*
 * func_001D2F50:
 * Looks up per-entity float table parameters indexed by entity->field_0xc46 * 0x100,
 * computes quotient and remainder of param_3 by table[idx].divisor,
 * computes two 2D affine/interpolated coordinates using the quotient, remainder,
 * scale factor, and base offset, stores them into globals, and tail-calls func_001D2910.
 *
 * Notice the R5900 instructions at 0x1D2F94, 0x1D2FE4, 0x1D2FE8, 0x1D3008, 0x1D300C:
 * 70a02628: madd / div variant or EE specific instruction
 * 4604281a, 4601185c: COP1 madd.s / msub.s (R5900 fused multiply-add on COP1: madd.s fd, fs, ft)
 * In standard C, madd.s corresponds to: (f3 * f4) + (f5 * f1) etc., or straightforward float expressions.
 */

struct SubTable {
    f32 pad_00[0];
};

extern void hud_sprite_enqueue_tweens(s32 arg0, void *arg1, s32 arg2);

extern f32 D_001D2F50_table[]; /* base offsets relative to gp */
/*
 * We can address the GP-relative symbols directly or via externs.
 * In the binary, the GP offsets are:
 * -0x3b74: D_001D2F50_base0
 * -0x3b70: D_001D2F50_base1
 * -0x3b6c: D_001D2F50_x_rem_scale
 * -0x3b68: D_001D2F50_y_rem_scale
 * -0x3b64: D_001D2F50_divisor
 * -0x3b60: D_001D2F50_x_quot_scale
 * -0x3b5c: D_001D2F50_y_quot_scale
 * -0x3ad4: D_001D2F50_global_scale
 * -0x2f10: D_001D2F50_param_arg1
 * -0x2e90: D_001D2F50_out0_dup
 * -0x2e88: D_001D2F50_out0
 * -0x2e8c: D_001D2F50_out1_dup
 * -0x2e84: D_001D2F50_out1
 */

/* Using raw byte-offset tables matching GP-relative references */
extern u8 D_0000C49C[]; /* gp - 0x3b64 */
extern u8 D_0000C494[]; /* gp - 0x3b6c */
extern u8 D_0000C52C[]; /* gp - 0x3ad4 */
extern u8 D_0000C4A0[]; /* gp - 0x3b60 */
extern u8 D_0000D0F0[]; /* gp - 0x2f10 */
extern u8 D_0000C48C[]; /* gp - 0x3b74 */
extern u8 D_0000C498[]; /* gp - 0x3b68 */
extern u8 D_0000C4A4[]; /* gp - 0x3b5c */
extern u8 D_0000C490[]; /* gp - 0x3b70 */

extern f32 D_0000D178;  /* gp - 0x2e88 */
extern f32 D_0000D170;  /* gp - 0x2e90 */
extern f32 D_0000D17C;  /* gp - 0x2e84 */
extern f32 D_0000D174;  /* gp - 0x2e8c */

void hud_powerup_b_anim_activate(u8 *param_1, s32 param_2, s32 param_3) {
    u32 offset = (u32)param_1[0xc46] << 8;

    f32 f_divisor = *(f32 *)(D_0000C49C + offset);
    f32 f4 = *(f32 *)(D_0000C494 + offset);
    f32 f_scale = *(f32 *)(D_0000C52C + offset);
    f32 f1 = *(f32 *)(D_0000C4A0 + offset);

    s32 divisor = (s32)f_divisor;
    s32 quot = param_3 / divisor;
    s32 rem = param_3 % divisor;

    f32 f_quot = (f32)quot;
    f32 f_rem = (f32)rem;

    f32 base0 = *(f32 *)(D_0000C48C + offset);
    f32 base1 = *(f32 *)(D_0000C490 + offset);
    f32 f_y_rem = *(f32 *)(D_0000C498 + offset);
    f32 f_y_quot = *(f32 *)(D_0000C4A4 + offset);

    f32 out0 = base0 + f_scale * (f_quot * f1 + f_rem * f4);
    D_0000D178 = out0;
    D_0000D170 = out0;

    f32 out1 = base1 + f_scale * (f_quot * f_y_quot + f_rem * f_y_rem);
    D_0000D17C = out1;
    D_0000D174 = out1;

    hud_sprite_enqueue_tweens(param_2, D_0000D0F0, 1);
}
