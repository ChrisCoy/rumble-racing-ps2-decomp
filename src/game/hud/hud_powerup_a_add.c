/* @orig func_001D38C0 0x001D38C0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 hud_sprite_pool_spawn(void *mgr, void *config); /* func_001D6510 */
extern s32 hud_powerup_a_append(u32, u32, u32); /* func_001D2A20 */
extern void hud_powerup_a_set_blink(u32, u32, s32); /* func_001D2380 */
extern void hud_sprite_enqueue_tweens(u32, void *, s32); /* func_001D2910 */

/*
 * Global variables referenced via $gp offsets
 */
extern u8 *D_001D0000; /* base placeholder if needed */

/* gp offsets:
 * -0x2820: ptr array / table base
 * -0x3b80: table base for float divisor
 * -0x3ab8: table base float
 * -0x3ad4: table base float scale
 * -0x3adc: table base float
 * -0x3ab4: table base float
 * -0x3ad8: table base float
 * -0x3b88: table base float
 * -0x3b7c: table base float
 * -0x3b90: table base float
 * -0x3b84: table base float
 * -0x3b78: table base float
 * -0x3b8c: table base float
 * -0x2b20: output float 0
 * -0x2b1c: output float 1
 * -0x2b18: output float 2
 * -0x2b14: output float 3
 * -0x2ba0: buffer passed to func_001D2910
 */
/* config table pointer lives at gp-0x2820 */
extern f32 D_FFFFC480[];
extern f32 D_FFFFC548[];
extern f32 D_FFFFC52C[];
extern f32 D_FFFFC524[];
extern f32 D_FFFFC54C[];
extern f32 D_FFFFC528[];
extern f32 D_FFFFC478[];
extern f32 D_FFFFC484[];
extern f32 D_FFFFC470[];
extern f32 D_FFFFC47C[];
extern f32 D_FFFFC488[];
extern f32 D_FFFFC474[];
extern f32 D_FFFFD4E0;
extern f32 D_FFFFD4E4;
extern f32 D_FFFFD4E8;
extern f32 D_FFFFD4EC;
extern u8  D_FFFFD460[];

/*
 * func_001D38C0:
 * Computes coordinates/transforms for an indexed object or track element,
 * performs divisional lookup and interpolation, stores 4 float results to globals,
 * and notifies subsystems via helper calls.
 */
void hud_powerup_a_add(u8 *obj, u32 index)
{
    u32 handle;
    s32 quotient, remainder;
    s32 div_val;
    s32 id;
    u32 byte_idx;
    u32 offset;
    f32 scale;
    f32 f_quot, f_rem;

    // Table entry store: *(gp[-0x2820] + (index & 0xff) * 80 + 0x48) = obj + 0xc89;
    {
        u8 *config = (u8 *)GP32(-0x2820) + (index & 0xff) * 0x50;
        *(u32 *)(config + 0x48) = (u32)(obj + 0xc89);
        handle = hud_sprite_pool_spawn(obj + 0xc14, config);
    }
    id = hud_powerup_a_append((u32)obj, handle, index);
    hud_powerup_a_set_blink((u32)obj, (u32)id, 3);

    byte_idx = obj[0xc46];
    offset = byte_idx << 8;

    div_val = (s32)*(f32 *)((u8 *)D_FFFFC480 + offset);
    scale = *(f32 *)((u8 *)D_FFFFC52C + offset);

    D_FFFFD4E0 = *(f32 *)((u8 *)D_FFFFC548 + offset) + *(f32 *)((u8 *)D_FFFFC524 + offset);

    quotient = id / div_val;
    remainder = id % div_val;

    f_quot = (f32)quotient;
    f_rem = (f32)remainder;

    byte_idx = obj[0xc46];
    offset = byte_idx << 8;

    D_FFFFD4E4 = *(f32 *)((u8 *)D_FFFFC54C + offset) + *(f32 *)((u8 *)D_FFFFC528 + offset);

    D_FFFFD4E8 = *(f32 *)((u8 *)D_FFFFC470 + offset) +
                 scale * (f_rem * *(f32 *)((u8 *)D_FFFFC478 + offset) +
                          f_quot * *(f32 *)((u8 *)D_FFFFC484 + offset));

    D_FFFFD4EC = *(f32 *)((u8 *)D_FFFFC474 + offset) +
                 scale * (f_rem * *(f32 *)((u8 *)D_FFFFC47C + offset) +
                          f_quot * *(f32 *)((u8 *)D_FFFFC488 + offset));

    hud_sprite_enqueue_tweens(handle, D_FFFFD460, 1);
}
