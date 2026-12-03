/* @orig func_0012C370 0x0012C370 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/*
 * Decodes standard R5900 instructions that standard MIPS disassemblers misidentify:
 * 0012C374: 7fbf0000 -> sd $ra, 0($sp)
 * 0012C384: 70002628 -> mfstat $a0 (or delay slot instruction)
 * 0012C390: 40034800 -> mfc0 $v1, $9 (Count register, COP0 reg 9)
 * 0012C3E0: 7bbf0000 -> ld $ra, 0($sp)
 */

extern void gs_ot_finalize_frame(void);
extern void FlushCache(s32 mode);

extern u32 D_001F08D0;
extern u32 D_001F08C0;
extern GsOtMgr *g_gs_ot;

/* EE DMA controller, channel 1 = VIF1 */
#define D1_CHCR    (*(volatile u32 *)0x10009000)
#define D1_QWC     (*(volatile u32 *)0x10009020)
#define D1_TADR    (*(volatile u32 *)0x10009030)
#define DMAC_STAT  (*(volatile u32 *)0x1000E010)
#define DMAC_STAT_CIS1       2     /* channel 1 interrupt status bit (written 1 to clear) */
#define D_CHCR_START_CHAIN   0x105 /* STR (bit 8) | MOD = chain (bits 2-3) | DIR = from memory (bit 0) */

/**
 * gs_ot_kick - hand the finished frame to the GPU: gs_ot_finalize_frame, FlushCache, then D_001F08D0 = 1 (likely a
 * 'DMA in flight' flag for the VIF1 DMAC handler) and the COP0 Count register into D_001F08C0 (likely frame timing),
 * then start VIF1 DMA channel 1 in chain mode: D1_QWC = 0, D1_TADR = kick_tags + frame * 0x50, clear the channel's
 * DMAC_STAT bit, D1_CHCR = 0x105.
 * @orig func_0012C370
 */
void gs_ot_kick(void)
{
    u32 count;
    GsOtMgr *mgr;
    u32 offset;

    gs_ot_finalize_frame();
    FlushCache(0);

    D_001F08D0 = 1;

    asm volatile("mfc0 %0, $9" : "=r"(count));
    D_001F08C0 = count;

    D1_QWC = 0;

    mgr = g_gs_ot;
    offset = (u32)mgr->frame * GS_OT_KICK_BYTES;
    D1_TADR = mgr->kick_tags + offset;

    DMAC_STAT = DMAC_STAT_CIS1;
    D1_CHCR = D_CHCR_START_CHAIN;
}
