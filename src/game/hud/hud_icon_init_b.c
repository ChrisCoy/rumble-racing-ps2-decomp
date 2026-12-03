/* @orig func_001D28E0 0x001D28E0 */
#include "ps2types.h"

extern void hud_sprite_bind_tex(void *desc, u32 tex_id, u32 slot_id);

/* Binds a HUD icon visual descriptor (bank B) from a {tex_id, slot_id} pair and clears field +0x4C. */
void hud_icon_init_b(void *desc, const u32 *tex_pair)
{
    hud_sprite_bind_tex(desc, tex_pair[0], tex_pair[1]);
    *(u32 *)((u8 *)desc + 0x4C) = 0;
}
