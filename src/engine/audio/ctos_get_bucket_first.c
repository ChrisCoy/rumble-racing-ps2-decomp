/* @orig func_00125CF0 0x00125CF0 */
#include "ps2types.h"

typedef struct CtosBucket {
    s16 first_idx;
    s16 count;
    u8 pad[8];
} CtosBucket;

extern CtosBucket D_0000E6D0[]; /* gp-relative twin of D_001EFDC0 (77 buckets) */

/**
 * ctos_get_bucket_first - return the first entry index of CtosBucket[bucket_idx], or -1 if empty.
 *
 * 3 callers (func_00177140, func_00177400, func_001B0B90).
 * @orig func_00125CF0
 */
s32 ctos_get_bucket_first(u32 bucket_idx) {
    CtosBucket *bucket = &D_0000E6D0[bucket_idx & 0xFF];
    if (bucket->count > 0) {
        return bucket->first_idx;
    }
    return -1;
}
