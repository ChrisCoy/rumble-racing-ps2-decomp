/* @orig func_001C4BF0 0x001C4BF0 */
#include "ps2types.h"

/* Computes required 1 KB memory card clusters for a save directory: file_sizes[0]=count (<19), [1..count]=byte sizes. */
s32 memcard_calc_save_clusters(s32 *file_sizes)
{
    s32 count = file_sizes[0];
    s32 total;
    s32 i;

    if (count < 0 || count >= 19) {
        return -1;
    }

    total = 2;
    if (count != 0) {
        total += (count + 1) / 2;
    }
    for (i = 0; i < count; i++) {
        total += (file_sizes[i + 1] + 0x3ff) / 1024;
    }

    return total;
}
