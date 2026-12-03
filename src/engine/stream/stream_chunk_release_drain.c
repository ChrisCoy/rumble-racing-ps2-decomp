/* @orig func_00126830 0x00126830 */
#include "ps2types.h"

#define STREAM_RELEASE_RING_SIZE 64

extern void stream_buf_release_ref(void *buf);
extern s32 D_001EF994;                          /* release ring read cursor ($gp-0x1D5C) */
extern s32 D_001EF890[STREAM_RELEASE_RING_SIZE]; /* deferred chunk release ring ($gp-0x1E60) */

/* Drains all pending stream buffer pointers from the 64-slot deferred release ring. */
void stream_chunk_release_drain(void)
{
    while (D_001EF890[D_001EF994] != 0) {
        stream_buf_release_ref((void *)D_001EF890[D_001EF994]);
        D_001EF890[D_001EF994] = 0;
        D_001EF994++;
        if (D_001EF994 >= STREAM_RELEASE_RING_SIZE) {
            D_001EF994 = 0;
        }
    }
}
