#include "ps2types.h"

static inline f32 u2f(u32 u) { union { u32 u; f32 f; } x = { u }; return x.f; }

extern u32 tex_bank_get(s32 index);                              /* func_00164530 */
extern s32 tex_bank_find_by_id(u32 bank, u16 packed_id);         /* func_00128600 */
extern void hud_sprite_bind_tex(void *sprite, s32 u, s32 v);     /* func_001D62F0 */

/*
 * hud_dial_bind_texture (@orig func_001D4BC0)
 *
 * Looks up the dial segment texture at (tex_u, tex_v) in texture bank 0,
 * caches its scaled half-extents (+0x5FC, +0x600), and binds the embedded
 * popup sprite at dial+0x540.
 */
void hud_dial_bind_texture(void *dial, s32 tex_u, s32 tex_v, f32 radius)
{
    u32 bank;
    s32 tex_idx;
    u16 packed_id;
    u32 tex_entry;
    u16 width;
    u16 height;

    *(f32 *)((u8 *)dial + 0x5F0) = radius;

    packed_id = (u16)((((tex_u >> 4) & 0x3FF) << 6) | ((tex_v >> 4) & 0x3F));
    bank = tex_bank_get(0);
    tex_idx = tex_bank_find_by_id(bank, packed_id);

    tex_entry = *(u32 *)(bank + 0xC) + (u32)(tex_idx * 72);
    *(u32 *)((u8 *)dial + 0x604) = tex_entry;

    width = *(u16 *)(tex_entry + 0x3E);
    *(f32 *)((u8 *)dial + 0x5FC) = (((u2f(0x3b000000) * (f32)width) * 0.5f) * u2f(0x3f333333)) * 1.25f;

    height = *(u16 *)(tex_entry + 0x40);
    *(f32 *)((u8 *)dial + 0x600) = (((u2f(0x3b124925) * (f32)height) * 0.5f) * 0.75f) * 1.25f;

    hud_sprite_bind_tex((u8 *)dial + 0x540, tex_u, tex_v);
}
