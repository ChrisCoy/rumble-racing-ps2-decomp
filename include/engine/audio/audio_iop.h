#ifndef READABLE_AUDIO_IOP_H
#define READABLE_AUDIO_IOP_H

#include "ps2types.h"

/*
 * EE <-> IOP audio SIF transfer queue types (TYPES ONLY).
 * Used by audio_iop_* (0x001B6100..0x001B6800).
 */

#define AUDIO_IOP_QUEUE_LEN       8
#define AUDIO_IOP_JOB_FREE        0
#define AUDIO_IOP_JOB_QUEUED      1
#define AUDIO_IOP_JOB_IN_FLIGHT   2
#define AUDIO_IOP_JOB_ACK         3

typedef struct AudioIopJob {
    u8  _pad_00[0x10];
    u32 src_addr;      /* 0x10: EE source buffer address */
    u32 size;          /* 0x14: transfer byte size */
    u32 flags;         /* 0x18: transfer flags / zeroed on enqueue */
    u8  status;        /* 0x1C: AUDIO_IOP_JOB_* state */
    u8  kind;          /* 0x1D: transfer kind (0=Cvkh,1=Cvkb,2=Cshd,3=VAGM,4=VAGB,5=cmd,6=ctrl) */
    u8  slot_id;       /* 0x1E: slot index (0..7) */
    u8  sub_arg;       /* 0x1F: auxiliary parameter */
    s32 iop_addr;      /* 0x20: destination IOP buffer address */
    u8  _pad_24[0x1C];
} AudioIopJob;         /* 0x40 bytes */

_Static_assert(sizeof(AudioIopJob) == 0x40, "AudioIopJob size");
_Static_assert(__builtin_offsetof(AudioIopJob, status) == 0x1C, "status offset");
_Static_assert(__builtin_offsetof(AudioIopJob, slot_id) == 0x1E, "slot_id offset");
_Static_assert(__builtin_offsetof(AudioIopJob, iop_addr) == 0x20, "iop_addr offset");

#endif /* READABLE_AUDIO_IOP_H */
