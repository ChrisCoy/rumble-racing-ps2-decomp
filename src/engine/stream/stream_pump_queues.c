/* @orig func_00123C50 0x00123C50 */
#include "ps2types.h"

extern void stream_start_read(void); /* func_001236B0 */

extern s32 D_001EF650;      /* -0x20a0($gp): ring buffer capacity */
extern u8  D_001EF9D5;      /* -0x1d1b($gp): async CD read in-flight flag */
extern s32 D_001EF9DC;      /* -0x1d14($gp): active stream slot index */
extern u8  D_001EF9E0[];    /* -0x1d10($gp): StreamSlot array (stride 0xD8, +0x10 = paused) */
extern void *D_001EFBAC;    /* -0x1b44($gp): active stream buffer list */
extern void *D_001EFBB0;    /* -0x1b40($gp): free stream buffer list */
extern s8  D_001EFBB4;      /* -0x1b3c($gp): read-request ring write index */
extern s8  D_001EFBB5;      /* -0x1b3b($gp): completed-read ring read index */
extern s8  D_001EFBB6;      /* -0x1b3a($gp): read-request ring read index */
extern void *D_001EFBC0[];  /* -0x1b30($gp): read-request buffer ring */
extern void *D_001EFCC0[];  /* -0x1a30($gp): completed-read buffer ring */

typedef struct StreamBufLink {
    struct StreamBufLink *next;
} StreamBufLink;

/**
 * stream_pump_queues - move stream buffers between free list, read-request ring, and active list.
 *
 * When the active stream is not paused (+0x10 == 0), moves free buffers from D_001EFBB0 into
 * D_001EFBC0 and calls stream_start_read if idle. When dequeue_completed != 0, drains completed
 * CD read buffers from D_001EFCC0 onto the tail of D_001EFBAC. Returns D_001EFBAC.
 * Called by stream_process_chunks.
 * @orig func_00123C50
 */
StreamBufLink *stream_pump_queues(s32 dequeue_completed) {
    s32 index;
    StreamBufLink *curr;
    StreamBufLink *buf;
    StreamBufLink *tail;

    index = D_001EF9DC;
    if (D_001EF9E0[index * 0xD8 + 0x10] == 0) {
        while ((buf = (StreamBufLink *)D_001EFBB0) != NULL) {
            D_001EFBB0 = buf->next;
            buf->next = NULL;
            D_001EFBC0[D_001EFBB4] = buf;
            D_001EFBB4++;
            if ((s32)D_001EFBB4 == D_001EF650) {
                D_001EFBB4 = 0;
            }
        }
        if (D_001EFBC0[D_001EFBB6] != NULL && D_001EF9D5 == 0) {
            stream_start_read();
        }
    }

    if (dequeue_completed != 0) {
        while ((buf = (StreamBufLink *)D_001EFCC0[D_001EFBB5]) != NULL) {
            D_001EFCC0[D_001EFBB5] = NULL;
            D_001EFBB5++;
            if ((s32)D_001EFBB5 == D_001EF650) {
                D_001EFBB5 = 0;
            }
            buf->next = NULL;
            if (D_001EFBAC == NULL) {
                D_001EFBAC = buf;
            } else {
                curr = (StreamBufLink *)D_001EFBAC;
                do {
                    tail = curr;
                    curr = tail->next;
                } while (curr != NULL);
                tail->next = buf;
            }
        }
    }

    return (StreamBufLink *)D_001EFBAC;
}
