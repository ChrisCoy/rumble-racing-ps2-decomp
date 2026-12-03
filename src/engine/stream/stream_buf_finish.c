/* @orig func_00123B60 0x00123B60 */
#include "ps2types.h"

typedef struct StreamBufNode {
    struct StreamBufNode *next;
    u32 read_offset;
    u32 cursor;
    s32 chunk_count;
} StreamBufNode;

extern StreamBufNode *D_001EFBAC; /* -0x1b44($gp): active stream buffers being parsed */
extern StreamBufNode *D_001EFBA8; /* -0x1b48($gp): stream buffers held by audio/MPEG consumers */

extern void stream_buf_return_free(StreamBufNode *buf); /* func_001234C0 */

/**
 * stream_buf_finish - retire the head stream buffer from D_001EFBAC after parsing its 0x6000 bytes.
 *
 * Called by stream_process_chunks. If no chunks still reference the buffer (chunk_count <= 0),
 * returns it immediately to the free list via stream_buf_return_free; otherwise appends it to
 * the in-use hold list D_001EFBA8 until consumers release their references.
 * @orig func_00123B60
 */
void stream_buf_finish(void) {
    StreamBufNode *buf;
    StreamBufNode *cur;

    buf = D_001EFBAC;
    D_001EFBAC = buf->next;
    buf->next = NULL;
    buf->cursor = 0;

    if (buf->chunk_count <= 0) {
        stream_buf_return_free(buf);
    } else {
        cur = D_001EFBA8;
        if (cur == NULL) {
            D_001EFBA8 = buf;
        } else {
            while (cur->next != NULL) {
                cur = cur->next;
            }
            cur->next = buf;
        }
    }
}
