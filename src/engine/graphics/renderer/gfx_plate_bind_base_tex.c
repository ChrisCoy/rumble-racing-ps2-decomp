#include "ps2types.h"

extern u32 tex_bank_get(s32 index); /* func_00164530 */
extern void tex_bank_clear_texture(u32 tex_bank, u32 packed_id);

/*
 * gfx_plate_bind_base_tex (@orig func_001CC120)
 *
 * Resolves texture bank 0 and binds texture ID 0x1420 for license-plate
 * rendering via func_00128650.
 */
void gfx_plate_bind_base_tex(void)
{
    u16 packed_id;
    u8 low_byte;
    u32 bank;

    packed_id = (packed_id & 0x003f) | 0x1400;
    low_byte = ((u8)packed_id & 0xc0) | 0x20;
    packed_id = (packed_id & 0xff00) | low_byte;

    bank = tex_bank_get(0);
    tex_bank_clear_texture(bank, (u32)packed_id);
}
