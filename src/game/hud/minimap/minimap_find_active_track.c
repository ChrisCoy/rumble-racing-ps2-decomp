/* @orig func_001C9250 0x001C9250 */
#include "ps2types.h"

extern s16 **D_001ED9F0;
extern s16 *D_001F2870[];
extern s32 D_001F28F0;

/**
 * Searches the pointer array D_001F2870 (length D_001F28F0) for the first
 * entry whose leading s16 equals 1, storing it (or NULL) into `*D_001ED9F0`.
 *
 * @orig func_001C9250
 */
void minimap_find_active_track(void)
{
    s32 i = 0;
    s16 **ptr = D_001F2870;

    *D_001ED9F0 = NULL;
    while (i < D_001F28F0) {
        s16 *entry = *ptr;
        if (*entry == 1) {
            *D_001ED9F0 = entry;
            return;
        }
        ptr++;
        i++;
    }
}
