/* @orig func_001AB220 0x001AB220 */
#include "ps2types.h"

extern void fx_bolt_emitter_render(void *trail, u32 seg_ptr);

/* Renders every 0x80-byte segment belonging to a single FX trail object. */
void fx_trail_render_segments(void *trail)
{
    s32 count = *(s32 *)((u8 *)trail + 0x84);
    s32 i;
    u32 offset = 0;

    (void)count;
    for (i = 0; i < *(s32 *)((u8 *)trail + 0x84); i++) {
        u32 base = *(u32 *)((u8 *)trail + 0x80);
        fx_bolt_emitter_render(trail, base + offset);
        offset += 0x80;
    }
}
