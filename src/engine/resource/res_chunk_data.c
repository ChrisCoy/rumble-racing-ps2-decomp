/* @orig func_00127D30 0x00127D30 */
#include "ps2types.h"
#include "engine/resource/res.h"

/**
 * res_chunk_data - find a sub-chunk of a node's data and return its payload.
 * Sub-chunks start with id (+0), size (+4) and type (+8); the payload follows at +0xC. Returns the payload of the first chunk with
 * this id and type. `type` 0 returns NULL. When nothing matches the walk ends at base + size and the result is that address + 0xC
 * (kept: callers of the original see it). 9 callers (Ctos, Cfun, Csac, Cact and the actor loaders).
 * @orig func_00127D30
 */
u8 *res_chunk_data(u8 *base, u32 size, u32 id, u32 type)
{
    u8 *cur = base;
    if (type == 0u) {
        return NULL;
    }
    while ((u32)(cur - base) < size) {
        if (*(u32 *)(cur + 8) == type && *(u32 *)cur == id) {
            return cur + 0x0c;
        }
        cur += *(u32 *)(cur + 4);
    }
    return cur + 0x0c;
}
