/* @orig func_001BD210 0x001BD210 */
#include "ps2types.h"

extern void fx_sun_readback_zbuf_patch(s32 slot_idx);
extern u8 *D_001ED120; /* environment/post-FX render-target state */

/* Updates all active environment render-target slots when enabled (+0x1B80). */
void env_rt_update_all(void)
{
    if (D_001ED120[0x1b80] != 0) {
        s32 count = *(s32 *)(D_001ED120 + 0x194c);
        s32 i;
        for (i = 0; i < count; i++) {
            fx_sun_readback_zbuf_patch(i);
        }
    }
}
