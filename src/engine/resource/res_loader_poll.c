/* @orig func_001248C0 0x001248C0 */
#include "ps2types.h"

typedef struct ReadyResEntry {
    struct ReadyResEntry *next;
    u32 res_node;
} ReadyResEntry;

typedef struct PoolList PoolList;

typedef struct StreamSlot {
    u8 pad_00[0x18];
    s16 unk_18;           /* 0x18 */
    s16 unk_1A;           /* 0x1A */
    u8 pad_1C[0xD4 - 0x1C];
    u8 state;             /* 0xD4 */
    u8 pad_D5[3];
} StreamSlot;
_Static_assert(sizeof(StreamSlot) == 0xD8, "StreamSlot size");
_Static_assert(__builtin_offsetof(StreamSlot, state) == 0xD4, "state offset");

extern void pool_push(PoolList *pool, ReadyResEntry *entry); /* func_00121760 */
extern void stream_open_av(void); /* func_00123540 */
extern void stream_reopen(void); /* func_00123610 */
extern void stream_process_chunks(void); /* func_001242A0 */
extern void stream_music_start(s32 arg0); /* func_001262C0 */

extern s32 D_001EF9DC;            /* active stream slot index */
extern s32 D_001EFBAC;            /* active stream buffer list head */
extern StreamSlot D_001EF9E0[];   /* stream slots (stride 0xD8) */
extern u32 D_001EF9B8;
extern u8 D_001EF9C4;
extern u8 D_001F21BE;
extern ReadyResEntry *D_001EFB94; /* completed ResNode FIFO */
extern PoolList *D_001EFB98;      /* ReadyResEntry free pool */

/**
 * res_loader_poll - step the active stream loader state machine and pop one ready ResNode.
 *
 * Called by res_dispatch_chunks in a drain loop (pump=1 on the first call, 0 thereafter).
 * When pump != 0, first runs stream_process_chunks. When no stream buffer is active
 * (D_001EFBAC == 0), advances stream->state (2->4, 3->5 via stream_reopen, 6->7 via
 * stream_open_av). Pops and returns the next ResNode pointer from D_001EFB94 (or 0 if empty).
 * @orig func_001248C0
 */
u32 res_loader_poll(s32 pump) {
    u32 res_node;
    s32 index;
    StreamSlot *stream;

    if (pump != 0) {
        stream_process_chunks();
    }

    index = D_001EF9DC;
    stream = &D_001EF9E0[index];
    if (D_001EFBAC == 0) {
        switch (stream->state) {
            case 2:
                D_001EF9B8 = 0;
                stream->state = 4;
                if ((D_001EF9C4 & 0x40) != 0) {
                    D_001EF9C4 &= ~0x40;
                    if (D_001F21BE != 0) {
                        stream_music_start(1);
                    }
                }
                break;

            case 3:
                D_001EF9C4 &= ~0x40;
                D_001EF9B8 = 0;
                stream_reopen();
                stream->state = 5;
                stream->unk_18 = 0x200;
                stream->unk_1A = -1;
                break;

            case 6:
                stream->unk_1A = -2;
                D_001EF9C4 &= ~0x40;
                D_001EF9B8 = 0;
                stream_open_av();
                stream->state = 7;
                break;

            default:
                break;
        }
    }

    if (D_001EFB94 != (ReadyResEntry *)0) {
        ReadyResEntry *entry = D_001EFB94;
        res_node = entry->res_node;
        D_001EFB94 = entry->next;
        pool_push(D_001EFB98, entry);
    } else {
        res_node = 0;
    }

    return res_node;
}
