#include "ps2types.h"

extern u8 *D_001F0F10; /* active 3D FX emitter list head */

/*
 * Enables (clears paused flag 0x4) the first FX emitter in D_001F0F10 matching `actor_id` (+0x4C).
 * The original leaf never writes $v0 and a caller relies on it surviving the call (car-select
 * freeze, bisected when this was still naked). The entry $v0 is captured and re-pinned at exit.
 */
void fx_emitter_enable_by_id(s32 actor_id)
{
    register u32 v0_in __asm__("$2");
    __asm__ volatile("" : "=r"(v0_in));
    u32 keep = v0_in;

    u8 *p = D_001F0F10;
    while (p != NULL) {
        if (*(s32 *)(p + 0x4c) == actor_id) {
            *(u32 *)(p + 0x28) &= ~4u;
            break;
        }
        p = *(u8 **)p;
    }

    {
        register u32 v0_out __asm__("$2") = keep;
        __asm__ volatile("" :: "r"(v0_out));
    }
}
