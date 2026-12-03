#include "ps2types.h"

/*
 * Builds a source-chain DMAC tag list in uncached memory (0x20000000) to feed
 * `size` bytes from `data_addr` into the IPU in chunks of up to 0xFFFF0 bytes.
 */
void ipu_build_src_chain(u32 dma_tag_buf, u32 data_addr, s32 size)
{
    u32 uncached_tag_ptr;
    u64 addr;

    data_addr &= 0x0FFFFFFF;
    addr = data_addr;
    uncached_tag_ptr = (dma_tag_buf & 0x0FFFFFFF) | 0x20000000;

    if (size <= 0) {
        return;
    }

    do {
        s32 chunk = 0xFFFF0;
        s32 qwc;
        u64 tag_id;
        u64 tag;

        if (size <= 0xFFFF0) {
            chunk = size;
        }

        *(u64 *)(uncached_tag_ptr + 8) = 0;
        size -= chunk;

        qwc = (chunk + 15) / 16;
        tag_id = (size == 0) ? 0 : 3; /* REFE (0) on last chunk, REF (3) otherwise */
        tag = (addr << 32) | ((u64)(u32)qwc) | tag_id;
        *(u64 *)uncached_tag_ptr = tag;

        addr += chunk;
        uncached_tag_ptr += 16;
    } while (size > 0);
}
