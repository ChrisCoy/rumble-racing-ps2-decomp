#include "ps2types.h"

/* Returns the GS texture VRAM block range (*out_base = 0xE00, *out_end = 0x14FF, return = 0x1500). */
s32 gs_get_vram_layout(s32 *out_base, s32 *out_end)
{
    *out_base = 0xe00;
    *out_end = 0x14ff;
    return 0x1500;
}
