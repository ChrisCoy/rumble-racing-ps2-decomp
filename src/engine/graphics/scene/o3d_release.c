/* @orig func_0016A030 0x0016A030 */
#include "ps2types.h"
#include "engine/graphics/o3d.h"
#include "engine/graphics/obf.h"

extern void o3d_free_obf_chunks(s32 a0, s32 a1);

/**
 * o3d_release - free the Obf trees of a loaded o3d resource (word view of the resource record).
 * Word 7 == 'o3da': word 0 points at a table (+4 first data offset, +8 buffer count, +0x10.. the buffer lengths, 8 bytes apart),
 * every buffer is walked with o3d_free_obf_chunks. Otherwise the resource is one buffer (word 1, length word 9).
 * Callers: RR_HandleO3d, RR_HandleO3da.
 * @orig func_0016A030
 */
void o3d_release(u32 *resource)
{
    if (resource[7] == O3D_TAG_O3DA) {
        u8 *data = (u8 *)*resource;
        s32 current_offset = *(s32 *)(data + 4);
        u8 *current_ptr = data + current_offset;
        u8 *entry_ptr = data;
        u32 count = *(u32 *)(data + 8);
        u32 i;
        for (i = 0; i < count; i++) {
            s32 length = *(s32 *)(entry_ptr + 0x10);
            o3d_free_obf_chunks((s32)current_ptr, length);
            current_ptr += length;
            entry_ptr += 8;
        }
    } else {
        o3d_free_obf_chunks(resource[1], resource[9]);
    }
}
