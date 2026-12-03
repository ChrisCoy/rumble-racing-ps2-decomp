/* @orig func_00169E00 0x00169E00 */
#include "ps2types.h"
#include "engine/graphics/o3d.h"
#include "engine/graphics/obf.h"

extern void *obf_load_tree(void *chunk, void *res_table);
extern void o3d_part_link_trees(void *part_obj, u32 param2, void *obf_table);
extern void o3d_expf_build_packets(void *expf_obj);

/**
 * o3d_parse_chunks - load the chunks of an o3d file and return its parts.
 *
 * Walks `length` bytes of chunks starting at `data`:
 *   'Obf '  obf_load_tree on the chunk body (+0x10); the tree goes to chunk + 0xC and to obf_table[id] (id = word at +8, < 32)
 *   'ExpF'  remembered as the current packet block
 *   'Gmd '  remembered as the current part descriptor
 *   'Part'  closes the part before it (if any): o3d_part_link_trees, next = head, part_idx and expf stored in the descriptor,
 *           o3d_expf_build_packets, descriptor becomes the new head; then part_idx = the id of this 'Part'
 * A part still open at the end is closed the same way. Returns the head of the part list (newest first). `param3` is only
 * passed on to o3d_part_link_trees, which ignores it. Callers: RR_HandleO3d, RR_HandleO3da.
 * @orig func_00169E00
 */
void *o3d_parse_chunks(u8 *data, u32 length, u32 param3) {
    u32 obf_table[32];
    u32 i;
    u8 *curr;
    s32 part_idx;
    void *head;
    u8 *expf_chunk;
    u8 *gmd_chunk;
    u32 tag;
    u32 chunk_size;
    part_idx = -2;
    head = NULL;
    expf_chunk = NULL;
    gmd_chunk = NULL;
    for (i = 0; i < 32; i += 2) {
        obf_table[i] = 0;
        obf_table[i + 1] = 0;
    }
    curr = data;
    do {
        tag = *(u32 *)(curr);
        chunk_size = *(u32 *)(curr + 4);
        if (tag == O3D_TAG_OBF) {
            u32 obf_id = *(u32 *)(curr + 8);
            u32 res = (u32)obf_load_tree(curr + 16, NULL);
            *(u32 *)(curr + 12) = res;
            obf_table[obf_id] = res;
        } else if (tag == O3D_TAG_EXPF) {
            expf_chunk = curr;
        } else if (tag == O3D_TAG_GMD) {
            gmd_chunk = curr;
        } else if (tag == O3D_TAG_PART) {
            if (part_idx != -2 && gmd_chunk != NULL) {
                o3d_part_link_trees(gmd_chunk, param3, obf_table);
                *(void **)(gmd_chunk + 8) = head;
                *(s8 *)(gmd_chunk + 0x6e) = (s8)part_idx;
                *(void **)(gmd_chunk + 0x68) = expf_chunk;
                o3d_expf_build_packets(expf_chunk);
                head = gmd_chunk;
                gmd_chunk = NULL;
                expf_chunk = NULL;
            }
            part_idx = *(s32 *)(curr + 8);
        }
        curr += chunk_size;
    } while ((u32)(curr - data) < length);
    if (gmd_chunk != NULL) {
        o3d_part_link_trees(gmd_chunk, param3, obf_table);
        *(void **)(gmd_chunk + 8) = head;
        *(s8 *)(gmd_chunk + 0x6e) = (s8)part_idx;
        *(void **)(gmd_chunk + 0x68) = expf_chunk;
        o3d_expf_build_packets(expf_chunk);
        head = gmd_chunk;
    }
    return head;
}
