/* @orig func_00125090 0x00125090 */
#include "ps2types.h"

typedef struct StreamBufNode {
    struct StreamBufNode *next;
    u8 pad_04[8];
    s32 ref_count;        /* 0x0C: remaining live chunk references */
} StreamBufNode;

extern StreamBufNode *D_001EFBA8; /* in-use stream buffer hold list */
extern void stream_buf_return_free(StreamBufNode *buf); /* func_001234C0 */

/**
 * stream_buf_release_ref - decrement a stream buffer's chunk ref_count and sweep 0-ref buffers to the free list.
 *
 * 4 callers (func_00124820, stream_chunk_release_enqueue, func_00126830, func_001B7C00).
 * @orig func_00125090
 */
void stream_buf_release_ref(StreamBufNode **chunk_owner)
{
    StreamBufNode *prev;
    StreamBufNode *curr;

    (*chunk_owner)->ref_count--;

    prev = D_001EFBA8;
    if (prev == NULL) {
        return;
    }

    while ((curr = prev->next) != NULL) {
        if (curr->ref_count == 0) {
            prev->next = curr->next;
            curr->next = NULL;
            stream_buf_return_free(curr);
        } else {
            prev = curr;
        }
    }

    curr = D_001EFBA8;
    if (curr->ref_count == 0) {
        D_001EFBA8 = curr->next;
        curr->next = NULL;
        stream_buf_return_free(curr);
    }
}
