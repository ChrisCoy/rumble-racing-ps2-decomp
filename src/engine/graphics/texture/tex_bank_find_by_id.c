/* @orig func_00128600 0x00128600 */
#include "ps2types.h"

/**
 * tex_bank_find_by_id - search a TexBank's 0x48-byte texture records for u16 ID `key` at +0x34.
 *
 * Returns the texture index on match, or 0x80000000u if not found.
 * 14 callers (obf_parse_node, o3d_expf_build_packets, etc.).
 * @orig func_00128600
 */
u32 tex_bank_find_by_id(s32 bank, u32 key)
{
    s16 count = *(s16 *)(bank + 2);
    u32 idx = 0;
    s32 offset = 0;
    s32 textures = *(s32 *)(bank + 0x0C);

    while (idx < (u32)count) {
        u16 id = *(u16 *)(textures + offset + 0x34);
        if ((u32)id == key) { /* lhu vs full $a1 (bnel): no u16 truncation of key */
            return idx;
        }
        offset += 0x48;
        idx++;
    }
    return 0x80000000u;
}
