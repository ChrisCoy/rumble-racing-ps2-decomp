#ifndef READABLE_FMV_DMA_H
#define READABLE_FMV_DMA_H

#include "ps2types.h"

/*
 * FMV / MPEG macroblock-to-GS GIF DMA packet builder (0x001A7B60..0x001A7F90).
 *
 * Types only: headers under include/ are not alias-mapped by
 * ps2tr/names.py, so extern declarations stay in each .c file.
 */

#define FMV_DMA_TAG_BUF_SIZE  0xA820   /* DMA tag list capacity */
#define FMV_DMA_PKT_BUF_SIZE  0x1C000  /* GIF A+D header packet buffer */

/* PS2 DMAC Channel 2 (GIF) & D_STAT registers */
#define FMV_REG_D2_CHCR       (*(volatile u32 *)0x1000A000)
#define FMV_REG_D2_QWC        (*(volatile u32 *)0x1000A020)
#define FMV_REG_D2_TADR       (*(volatile u32 *)0x1000A030)
#define FMV_REG_D_STAT        (*(volatile u32 *)0x1000E010)
#define FMV_D_STAT_GIF_BIT    4u
#define FMV_D2_CHCR_CHAIN_GO  0x105u

/* GS privileged / A+D register IDs used for macroblock uploads */
#define FMV_GS_REG_AD         0x0EULL
#define FMV_GS_REG_TEXFLUSH   0x3FULL
#define FMV_GS_REG_BITBLTBUF  0x50ULL
#define FMV_GS_REG_TRXPOS     0x51ULL
#define FMV_GS_REG_TRXREG     0x52ULL
#define FMV_GS_REG_TRXDIR     0x53ULL

typedef struct FmvDmaQword {
    u64 lo;
    u64 hi;
} FmvDmaQword;

typedef struct FmvDmaCtx {
    s32          tag_count;  /* +0x00: number of DMA tags appended */
    void        *tag_buf;    /* +0x04: 0xA820-byte DMA tag chain buffer */
    s32          pkt_count;  /* +0x08: number of GIF qwords appended */
    FmvDmaQword *pkt_buf;    /* +0x0C: 0x1C000-byte GIF packet buffer */
} FmvDmaCtx;

_Static_assert(sizeof(FmvDmaQword) == 0x10, "FmvDmaQword size");
_Static_assert(sizeof(FmvDmaCtx) == 0x10, "FmvDmaCtx size");
_Static_assert(__builtin_offsetof(FmvDmaCtx, tag_buf) == 0x04, "FmvDmaCtx.tag_buf");
_Static_assert(__builtin_offsetof(FmvDmaCtx, pkt_count) == 0x08, "FmvDmaCtx.pkt_count");
_Static_assert(__builtin_offsetof(FmvDmaCtx, pkt_buf) == 0x0C, "FmvDmaCtx.pkt_buf");

#endif /* READABLE_FMV_DMA_H */
