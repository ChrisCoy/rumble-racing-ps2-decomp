/* @orig func_0012C640 0x0012C640 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/*
 * Callee declarations
 */
extern void FlushCache(s32 mode);
extern void util_mem_copy(u32 dst, u32 src, u32 size);

/*
 * Global / structure declarations
 */

extern GsOtMgr *g_gs_ot;

/* Hardware DMAC Registers (PS2 EE) */
#define DMAC_CTRL           (*(volatile u8  *)0x1000E000)
#define DMAC_STAT           (*(volatile u32 *)0x1000E010)
#define D8_CHCR             (*(volatile u32 *)0x1000D000)
#define D8_MADR             (*(volatile u32 *)0x1000D010)
#define D8_QWC              (*(volatile u32 *)0x1000D020)
#define D8_SADR             (*(volatile u32 *)0x1000D080)

/**
 * gs_payload_copy - copy `qwc` quadwords into the current frame's payload buffer and return where they went.
 * A source in scratchpad (>= 0x70000000) of at least 0x41 quadwords goes through DMA channel 8 (fromSPR, polled to
 * completion); anything else is a plain util_mem_copy through the uncached alias (dst | 0x30000000).
 * payload_offset advances by qwc. Only caller: gs_ot_add_copy.
 * @orig func_0012C640
 */
u32 gs_payload_copy(u32 src, s32 qwc) {
    GsOtMgr *mgr = g_gs_ot;
    u32 dst = mgr->payload_base + (mgr->payload_offset << 4);

    if (src >= 0x70000000 && qwc >= 0x41) {
        FlushCache(0); /* FlushCache */

        D8_QWC = qwc;
        D8_MADR = dst;
        D8_SADR = src;

        DMAC_CTRL = (DMAC_CTRL & ~2) | ((0 & 1) << 1);
        DMAC_STAT = 0x100;
        D8_CHCR = 0x100;

        while ((DMAC_STAT & 0x100) == 0) {
            /* wait for transfer completion */
        }
    } else {
        util_mem_copy(dst | 0x30000000, src, qwc << 4);
    }

    g_gs_ot->payload_offset += qwc;
    return dst;
}
