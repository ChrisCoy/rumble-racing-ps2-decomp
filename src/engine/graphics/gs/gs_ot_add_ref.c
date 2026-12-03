/* @orig func_0012C290 0x0012C290 */
#include "ps2types.h"

/**
 * gs_ot_add_ref - add `qwc` quadwords at `src` to the current ordering-table bin as a DMA REF packet (17 callers).
 * Takes a 32-byte node from the current layer (cursor at layer + 0x2B144), writes the REF tag (0x30000000 | qwc, src)
 * plus a copy of the bin's current link, turns the bin tag into a NEXT tag pointing at the node and makes the node the
 * new insertion point (flag = 1 means the next insertion reads the node's second quadword). Which bin is current is
 * decided by gs_ot_select_bin through the insert_link / insert_flag pointers.
 * Inline asm keeps $v0: naked callers (001718F0) return whatever it held, so do not clean that up.
 * @orig func_0012C290
 */
void gs_ot_add_ref(u32 src, u32 qwc) {
    /* The original never writes $v0, and naked callers (001718F0) return whatever $v0 held: keep it. */
    register u32 v0_in __asm__("$2");
    __asm__ volatile("" : "=r"(v0_in));
    u8 *ctx = *(u8 * volatile *)(ps2_gp - 0x7C3C);
    u8 *base = *(u8 **)(ctx + 8);
    u32 *dst = *(u32 **)(base + 0x2B144);
    u32 **p_chain = *(u32 ***)(base + 0x2B114);
    u32 *p_flag = *(u32 **)(base + 0x2B118);
    u32 *tag = *p_chain;

    *(u32 **)(base + 0x2B144) = dst + 8;

    dst[0] = qwc | 0x30000000U;
    dst[1] = src;
    dst[2] = 0;
    dst[3] = 0;

    if (*p_flag == 1) {
        tag += 4;
    }

    dst[4] = tag[0];
    dst[5] = tag[1];
    dst[6] = tag[2];
    dst[7] = tag[3];

    tag[0] = 0x20000000U;
    tag[1] = (u32)dst;
    tag[2] = 0;
    tag[3] = 0;

    *p_chain = dst;
    *p_flag = 1;
    {
        register u32 v0_keep __asm__("$2") = v0_in;
        __asm__ volatile("" :: "r"(v0_keep));
    }
}
