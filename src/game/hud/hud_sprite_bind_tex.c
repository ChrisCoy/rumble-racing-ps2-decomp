#include "ps2types.h"
#include "game/hud.h"

extern u32 tex_bank_get(s32 slot);                        /* func_00164530 */
extern s32 tex_bank_find_by_id(void *bank, u16 tex_id);   /* func_00128600 */

/*
 * Initializes a HUD visual descriptor as a texture sprite (kind = 1).
 * Packs (x >> 4, y >> 4) into a 16-bit texture ID, looks up the 0x48-byte
 * TexBank record in bank 0, and stores half-width / half-height in
 * normalized 512x448 screen coordinates.
 */
void hud_sprite_bind_tex(HudVisualDesc *desc, s32 x, s32 y)
{
    u16 packed_id;
    void *bank;
    s32 index;
    u8 *entry;
    u16 tex_w;
    u16 tex_h;

    u32 x_part = ((u32)(x >> 4) & 0x3FF) << 6;
    u32 y_part = (u32)(y >> 4) & 0x3F;

    desc->kind = 1;

    packed_id = (u16)((packed_id & 0x3F) | x_part);
    packed_id = (u16)((packed_id & ~0x3F) | y_part);

    bank = (void *)tex_bank_get(0);
    index = tex_bank_find_by_id(bank, packed_id);

    /* index * 72 (0x48) offset from *(u8 **)(bank + 0xC) */
    entry = *(u8 **)((u8 *)bank + 0xC) + (index * 9) * 8;
    desc->u.sprite.tex_entry = entry;

    tex_w = *(u16 *)(entry + 0x3E);
    /* 0x3b000000 = 1.0f / 512.0f, 0x3f000000 = 0.5f */
    desc->u.sprite.half_w = 0.5f * (0.001953125f * (f32)tex_w);

    tex_h = *(u16 *)(entry + 0x40);
    /* 0x3b124925 = 1.0f / 448.0f, 0x3f000000 = 0.5f */
    desc->u.sprite.half_h = 0.5f * (0.0022321429f * (f32)tex_h);
}
