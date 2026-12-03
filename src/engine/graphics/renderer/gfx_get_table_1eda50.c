/* @orig func_001CB750 0x001CB750 */
#include "ps2types.h"

extern u32 D_001EDA50[];

/*
 * Returns a pointer to entry `index` in table D_001EDA50, falling back
 * to entry 0 if `index` is out of bounds (< 0 or >= 20).
 */
u32 *gfx_get_table_1eda50(s32 index) {
    if ((index < 0) || (index >= 20)) {
        index = 0;
    }
    return &D_001EDA50[index];
}
