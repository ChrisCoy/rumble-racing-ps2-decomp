/* @orig func_0015E970 0x0015E970 */
#include "ps2types.h"

extern u32 D_001F1CD0; /* active skidmark emitter list head */

/* Clears the skidmark emitter list and populates the 800-entry alternating quad-strip UV table at 0x001FD8E0. */
void skidmark_sys_init(void)
{
    f32 *uv = (f32 *)0x001FD8E0;
    f32 u = 0.0f;
    f32 v = 0.0f;
    s32 i;

    D_001F1CD0 = 0;

    for (i = 0; i < 0x320; i++, uv += 2) {
        uv[0] = u;
        uv[1] = v;
        if (u == 0.0f) {
            u = 1.0f;
        } else {
            u = 0.0f;
            if (v == 0.0f) {
                v = 1.0f;
            } else {
                v = 0.0f;
            }
        }
    }
}
