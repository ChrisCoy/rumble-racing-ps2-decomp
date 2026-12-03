/* @orig func_001236B0 0x001236B0 */
#include "ps2types.h"

extern s32 cdrom_read_async(s32 cd_handle, void *dst, s32 size, u32 file_offset); /* async CD read */
extern void stream_buf_return_free(u32 buf); /* func_001234C0 */

extern s8 D_001EF644;      /* -0x20ac($gp): global stream read inhibit flag */
extern s32 D_001EF650;     /* -0x20a0($gp): ring buffer capacity */
extern s32 D_001EF9C8;     /* -0x1d28($gp): consecutive read error count */
extern u8 D_001EF9D5;      /* -0x1d1b($gp): async CD read in-flight flag */
extern s32 D_001EF9DC;     /* -0x1d14($gp): active stream slot index */
extern u8 D_001EF9E0[];    /* -0x1d10($gp): StreamSlot array (stride 0xD8) */
extern s8 D_001EFBB6;      /* -0x1b3a($gp): read-request ring tail index */
extern u32 D_001EFBB8;     /* -0x1b38($gp): buffer currently being read */
extern u32 D_001EFBC0[];   /* -0x1b30($gp): read-request buffer ring */

typedef struct StreamSlotHead {
    s32 cd_handle;         /* 0x00 */
    u32 file_size;         /* 0x04 */
    u32 read_offset;       /* 0x08 */
    u32 unk_0C;            /* 0x0C */
    u8 paused;             /* 0x10 */
} StreamSlotHead;

/**
 * stream_start_read - dequeue the next read-request buffer and kick an async 0x6000-byte CD read.
 *
 * Called by stream_pump_queues when the read-request ring (D_001EFBC0) is non-empty and no
 * read is in flight (D_001EF9D5 == 0). Reads into buf+0x40 at stream->read_offset; on error,
 * increments D_001EF9C8 and returns the buffer to the free list via stream_buf_return_free.
 * @orig func_001236B0
 */
void stream_start_read(void) {
    if (D_001EF644 != 0) {
        return;
    }

    StreamSlotHead *stream = (StreamSlotHead *)&D_001EF9E0[D_001EF9DC * 0xD8];
    u32 buf = D_001EFBC0[D_001EFBB6];
    if (buf != 0 && stream->paused == 0 && stream->cd_handle >= 0) {
        D_001EFBC0[D_001EFBB6] = 0;
        D_001EFBB6++;
        if (D_001EFBB6 == D_001EF650) {
            D_001EFBB6 = 0;
        }
        D_001EFBB8 = buf;
        *(u32 *)(buf + 4) = stream->read_offset;
        D_001EF9D5 = 1;
        if (cdrom_read_async(stream->cd_handle, (void *)(buf + 0x40), 0x6000, stream->read_offset) < 0) {
            D_001EF9D5 = 0;
            D_001EF9C8++;
            stream_buf_return_free(D_001EFBB8);
        } else {
            D_001EF9C8 = 0;
        }
    }
}
