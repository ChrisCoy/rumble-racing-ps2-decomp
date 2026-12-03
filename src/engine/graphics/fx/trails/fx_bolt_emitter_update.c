/* @orig func_001AA910 0x001AA910 */
#include "ps2types.h"

extern void fx_bolt_step_arc(void *emitter, void *arc, f32 dt); /* func_001AA7B0 */

/**
 * Steps all active lightning bolt arcs (`count` at +0x84, array at +0x80,
 * stride 0x80) in `emitter` via fx_bolt_step_arc.
 *
 * @orig func_001AA910
 */
void fx_bolt_emitter_update(f32 dt, u8 *emitter)
{
    s32 i;
    u8 *arc;
    s32 count = *(s32 *)(emitter + 0x84);
    u8 *base = *(u8 **)(emitter + 0x80);

    for (i = 0, arc = base; i < count; i++, arc += 0x80) {
        fx_bolt_step_arc(emitter, arc, dt);
    }
}
