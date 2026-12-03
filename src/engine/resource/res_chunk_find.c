/* @orig func_00127DB0 0x00127DB0 */
#include "ps2types.h"
#include "engine/resource/res.h"

/**
 * res_chunk_find - like res_chunk_data but returns the chunk header (id +0, size +4, type +8) instead of the payload.
 * When nothing matches (and size > 0) it returns the last chunk it inspected, not NULL (kept: the original sets the result on every
 * pass). 4 callers (Cfun, Csac, Cact, func_001AE570).
 * @orig func_00127DB0
 */
void *res_chunk_find(void *base, u32 total_size, u32 id, u32 type) {
    u8 *cur = (u8 *)base;
    void *result = NULL;
    s32 found = 0;
    while (!found && (u32)(cur - (u8 *)base) < total_size) {
        u32 *hdr = (u32 *)cur;
        result = cur;
        if (hdr[2] == type && hdr[0] == id) {
            found = 1;
        } else {
            cur += hdr[1];
        }
    }
    return result;
}
