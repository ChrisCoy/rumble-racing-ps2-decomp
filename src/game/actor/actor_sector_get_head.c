/* @orig func_0016E170 0x0016E170 */
#include "ps2types.h"

extern u32 D_001f25fc;
extern u32 *D_001f2600;

/**
 * Wraps `(base + offset)` into `[0, D_001f25fc)` and returns the sector actor
 * list head `D_001f2600[index]`.
 *
 * @orig func_0016E170
 */
u32 actor_sector_get_head(s32 base, s32 offset)
{
    s32 index = base + offset;

    if (index < 0) {
        index += D_001f25fc;
    } else {
        u32 limit = D_001f25fc;
        if ((u32)index >= limit) {
            index -= limit;
        }
    }
    return D_001f2600[(u32)index];
}
