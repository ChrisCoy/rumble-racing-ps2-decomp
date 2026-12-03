/* @orig func_001D28B0 0x001D28B0 */
#include "ps2types.h"

extern void hud_sprite_bind_tex(void *desc, u32 tex_id, u32 slot_id);

/* Binds a HUD icon visual descriptor (bank A) from a {tex_id, slot_id} pair and clears field +0x4C. */
void hud_icon_init_a(u8 *desc, const u32 *tex_pair)
{
    hud_sprite_bind_tex(desc, tex_pair[0], tex_pair[1]);
    *(u32 *)(desc + 0x4C) = 0;
}
