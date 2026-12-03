/* @orig func_001CB720 0x001CB720 */
#include "ps2types.h"

extern u32 D_001EDA00[];

/* Returns a pointer to element `index` of D_001EDA00, clamping out-of-range indices to 0. */
u32 *gfx_get_table_1eda00(s32 index) {
    if (index < 0 || index >= 19) {
        index = 0;
    }
    return &D_001EDA00[index];
}
