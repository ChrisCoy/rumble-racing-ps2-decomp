/* @orig func_001D24A0 0x001D24A0 */
#include "ps2types.h"

extern u32 hud_sprite_get_sub(u32 sprite);
extern void hud_sprite_sub_set_bounds(u32 sub, void *min_xy, void *max_xy);
/* EABI: a=$f12 b=$f13 c=$f14 sub=$a0 flag=$a1 */
extern void hud_sprite_sub_start_blink(f32 a, f32 b, f32 c, u32 sub, u32 flag);

extern u8 D_001E5060[]; /* 0x80-byte powerup descriptor table */

/* Sets tray-B entry `index` blink flag and starts its sprite blink animation from D_001E5060. */
void hud_powerup_b_set_blink(u8 *player_hud, s32 index, u8 flag, f32 blink_scale) {
    u8 *entry = player_hud + index * 12 + 0xbc0;
    entry[1] = flag;
    u32 sprite = *(u32 *)(entry + 4);
    u64 sub = (u64)hud_sprite_get_sub(sprite);
    u32 desc_off = (u32)entry[0] << 7;
    u8 *desc = &D_001E5060[desc_off];
    hud_sprite_sub_set_bounds(sub, desc + 0x40, desc + 0x50);
    f32 period = *(f32 *)(desc + 0xc);
    hud_sprite_sub_start_blink(period, blink_scale, 0.5f, sub, 0);
}
