#ifndef READABLE_MPEG_H
#define READABLE_MPEG_H

#include "ps2types.h"

/*
 * MPEG / FMV bitstream ring queue and chunk header types (TYPES ONLY).
 * Used by mpeg_bs_ring_* / mpeg_bs_callback (0x001B7B70..0x001B7D10).
 */

#define MPEG_BS_RING_CAPACITY 1024
#define MPEG_BS_PREBUFFER_MIN 64

typedef struct MpegBsRing {
    u32 items[MPEG_BS_RING_CAPACITY]; /* 0x0000: queued stream buffer handles */
    u32 write_idx;                    /* 0x1000: next enqueue index */
    u32 read_idx;                     /* 0x1004: next dequeue index */
    s32 count;                        /* 0x1008: number of queued chunks */
} MpegBsRing;                         /* 0x100C bytes */

typedef struct MpegBsChunk {
    u8  _pad_00[0x14];
    s32 data_size;    /* 0x14: payload byte count */
    u8  keep_trailer; /* 0x18: 0 -> strip 0x10-byte trailer; non-zero -> keep full size */
    u8  _pad_19[0x27];
    u8  payload[1];   /* 0x40: start of MPEG elementary stream data */
} MpegBsChunk;

#endif /* READABLE_MPEG_H */
