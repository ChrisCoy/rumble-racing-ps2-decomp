#include "ps2types.h"

typedef struct StreamBufRef {
    u8  pad_00[0x0C];
    s32 ref_count; /* +0x0C */
} StreamBufRef;

/* Increments the reference count (+0x0C) on the stream buffer pointed to by `*buf_ptr`. */
void stream_buf_add_ref(StreamBufRef **buf_ptr)
{
    (*buf_ptr)->ref_count++;
}
