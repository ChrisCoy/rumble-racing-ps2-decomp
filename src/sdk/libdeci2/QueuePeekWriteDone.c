/* @orig func_0010A6C8 0x0010A6C8 */
#include "ps2types.h"

typedef struct {
    u32 size;       /* 0x00 */
    u32 count;      /* 0x04 */
    u8 *read_ptr;   /* 0x08 */
    u8 *write_ptr;  /* 0x0C */
} Queue;

/* Advances the queue write pointer by one byte (wrapping at buffer end) and increments count. */
void QueuePeekWriteDone(Queue *queue) {
    u8 *write_ptr;
    u8 *end;

    queue->count++;
    write_ptr = queue->write_ptr + 1;
    queue->write_ptr = write_ptr;
    end = (u8 *)queue + queue->size + sizeof(Queue);
    if (write_ptr == end) {
        queue->write_ptr = (u8 *)(queue + 1);
    }
}
