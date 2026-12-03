/* @orig func_001234C0 0x001234C0 */
#include "ps2types.h"

typedef struct StreamBufNode {
    struct StreamBufNode *next;
    u32 read_offset;
    u32 cursor;
    u32 chunk_count;
} StreamBufNode;

extern StreamBufNode *D_001EFBB0; /* -0x1b40($gp): free stream buffer list */

/**
 * stream_buf_return_free - clear a stream buffer's chunk_count and append it to the free list.
 *
 * 4 callers (stream_start_read, func_001237B0, stream_buf_finish, func_00125090).
 * @orig func_001234C0
 */
void stream_buf_return_free(StreamBufNode *buf) {
    StreamBufNode *curr;
    StreamBufNode *next;

    buf->chunk_count = 0;
    curr = D_001EFBB0;
    if (curr == 0) {
        D_001EFBB0 = buf;
        return;
    }

    while ((next = curr->next) != 0) {
        curr = next;
    }
    curr->next = buf;
}
