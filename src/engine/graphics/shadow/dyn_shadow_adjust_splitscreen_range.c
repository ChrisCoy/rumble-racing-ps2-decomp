/* @orig func_001B4470 0x001B4470 */
#include "ps2types.h"

extern s32 D_001F21D0;

/* Linearly interpolates *dst toward *src by 0.25 when D_001F21D0 >= 2. */
void dyn_shadow_adjust_splitscreen_range(f32 *src, f32 *dst) {
    if (D_001F21D0 >= 2) {
        *dst = *src + 0.25f * (*dst - *src);
    }
}
