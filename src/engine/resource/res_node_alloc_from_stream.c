/* @orig func_001239C0 0x001239C0 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern s32 script_eval(u8 *ptr, s32 arg1, s32 arg2, s32 arg3); /* func_00126AD0 */
extern void *heap_alloc(u32 size, u32 mode, u32 align); /* func_00120E60 */
extern void util_mem_copy(void *dst, void *src, u32 len); /* func_00120330 */

#define RES_TAG_CPYR  RES_FOURCC('C', 'p', 'y', 'r')

/**
 * res_node_alloc_from_stream - validate a 'SHDR' stream header and allocate its ResNode + payload buffer.
 *
 * Called by stream_process_chunks on 'SHOC'/'SHDR'. For 'Csac' computes extra header bytes from
 * offsets +0x30/+0x34; other tags validate via func_00126AD0. Forces heap mode 1 for 'txf ',
 * 'Cpyr', and 'Cact', allocates a 64-byte-aligned ResNode followed by payload, copies the
 * header fields into node+0x18..0x33, and sets node->data to the aligned payload start.
 * @orig func_001239C0
 */
s32 res_node_alloc_from_stream(u8 **out_node, u8 *shdr) {
    u32 tag;
    s32 is_valid;
    s32 extra_hdr;
    s32 padding;
    u32 rem;
    u8 *node_buf;

    tag = *(u32 *)(shdr + 0x18);
    if (tag == RES_TAG_CSAC) {
        u32 len1 = *(u32 *)(shdr + 0x30);
        u32 len2 = *(u32 *)(shdr + 0x34);
        is_valid = 1;
        extra_hdr = (((len1 + len2) + 3) & ~3) + 8;
    } else {
        u32 sub_offset = *(u32 *)(shdr + 0x30);
        extra_hdr = 0;
        is_valid = script_eval(shdr + 0x38, 0, -1, 0);
        if (is_valid != 0) {
            script_eval(shdr + 0x38 + sub_offset, 0, -1, 0);
        }
    }

    if (is_valid != 0) {
        tag = *(u32 *)(shdr + 0x18);
        if (tag == RES_TAG_TXF) {
            *(u32 *)(shdr + 0x14) = 1;
        }
        if (*(u32 *)(shdr + 0x18) == RES_TAG_CPYR) {
            *(u32 *)(shdr + 0x14) = 1;
        }
        if (*(u32 *)(shdr + 0x18) == RES_TAG_CACT) {
            *(u32 *)(shdr + 0x14) = 1;
        }

        rem = (extra_hdr + 0x34) & 0x3F;
        padding = 0;
        if (rem != 0) {
            padding = 0x40 - rem;
        }

        node_buf = (u8 *)heap_alloc(
            *(u32 *)(shdr + 0x20) + (extra_hdr + 0x34) + padding,
            *(u32 *)(shdr + 0x14),
            0x40
        );
        out_node[0] = node_buf;
        *(u32 *)(node_buf + 0x14) = 0;
        out_node[1] = NULL;

        util_mem_copy(node_buf + 0x18, shdr + 0x14, extra_hdr + 0x1C);
        *(u8 **)node_buf = node_buf + extra_hdr + padding + 0x34;
        *(u32 *)(node_buf + 0x04) = 0;
        *(u32 *)(node_buf + 0x08) = 0;
        *(u32 *)(node_buf + 0x0C) = 0;
        *(u32 *)(node_buf + 0x10) = 0;
    }

    return 0;
}
