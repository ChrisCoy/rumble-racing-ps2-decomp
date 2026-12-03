/* @orig func_001ABAE0 0x001ABAE0 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern void *heap_alloc(u32 size, u32 alloc_mode, u32 align); /* func_00120E60 */
extern void util_mem_copy(void *dst, u32 src, u32 size); /* func_00120330 */

/**
 * audio_bank_wrap_subchunk - allocate a 64-byte-aligned ResNode and copy a sub-bank payload after it.
 *
 * Called by RR_HandleAudioBank to split 'Cvkh' and 'Cvkb' sub-banks out of a 'Ceng' chunk.
 * Places the copied payload at +0x40, sets node->data, node->tag, node->param, and node->param2.
 * @orig func_001ABAE0
 */
ResNode *audio_bank_wrap_subchunk(u32 src, u32 size, s32 tag, s32 slot_id, u32 alloc_mode)
{
    u32 alloc_size;
    u32 rem;
    ResNode *node;

    alloc_size = size + 0x40;
    rem = alloc_size & 0x3F;
    if (rem != 0) {
        alloc_size += (0x40 - rem);
    }

    node = (ResNode *)heap_alloc(alloc_size, alloc_mode, 0x40);
    if (node != NULL) {
        node->data = (u32)((u8 *)node + 0x40);
        node->tag = (u32)tag;
        node->param = (u32)slot_id;
        node->param2 = size;
        util_mem_copy((u8 *)node + 0x40, src, size);
    }

    return node;
}
