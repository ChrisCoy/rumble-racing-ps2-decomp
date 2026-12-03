/* @orig func_00169FC0 0x00169FC0 */
#include "ps2types.h"
#include "engine/graphics/o3d.h"
#include "engine/graphics/obf.h"

extern void obf_free_tree(u32 tree);

/**
 * o3d_free_obf_chunks - free the tree of every 'Obf ' chunk in a chunk buffer of `length` bytes (tree pointer at chunk + 0xC).
 * Caller: o3d_release.
 * @orig func_00169FC0
 */
void o3d_free_obf_chunks(u8 *buffer, u32 length)
{
    u8 *current = buffer;
    do {
        u32 tag = *(u32 *)current;
        u32 chunk_size = *(u32 *)(current + 4);
        if (tag == O3D_TAG_OBF) {
            obf_free_tree(*(u32 *)(current + 12));
        }
        current += chunk_size;
    } while ((u32)(current - buffer) < length);
}
