/* @orig func_00123610 0x00123610 */
#include "ps2types.h"

typedef struct StreamSlot {
    u32 cd_handle;         /* 0x00 */
    u32 file_size;         /* 0x04 */
    u32 read_offset;       /* 0x08 */
    u8 pad_0C[4];          /* 0x0C */
    u8 paused;             /* 0x10 */
    u8 active;             /* 0x11 */
    u8 pad_12[2];          /* 0x12 */
    u16 buf_counter;       /* 0x14 */
    u16 ctrl_limit;        /* 0x16 */
    u8 pad_18[4];          /* 0x18 */
    u32 chunk_offset;      /* 0x1C */
    u32 chunk_len;         /* 0x20 */
    u32 total_size;        /* 0x24 */
    u8 pad_28[4];          /* 0x28 */
    u32 *ctos_data;        /* 0x2C (ctos_data[-1] = owning ResNode) */
    u8 pad_30[0x64];       /* 0x30 - 0x93 */
    u8 name[0x44];         /* 0x94 - 0xD7 */
} StreamSlot;
_Static_assert(sizeof(StreamSlot) == 0xD8, "StreamSlot size");

extern s32 D_001EF9DC;
extern StreamSlot D_001EF9E0[];

extern void cdrom_close(u32 handle); /* func_00122270 */
extern u32 cdrom_open(void *path); /* func_001221A0 */
extern void res_remove(u32 node); /* func_00127C20 */
extern u32 cdrom_file_size(u32 handle); /* func_00122290 */

/**
 * stream_reopen - close and reopen the active stream slot's file and release its Ctos resource.
 *
 * Called by res_loader_poll on state 3 -> 5. Reopens stream->name via cdrom_open, removes
 * the previous Ctos ResNode (stored at ctos_data[-1] by RR_HandleCtos), and resets counters.
 * @orig func_00123610
 */
void stream_reopen(void) {
    StreamSlot *stream = &D_001EF9E0[D_001EF9DC];

    cdrom_close(stream->cd_handle);
    stream->ctrl_limit = 0xFFFF;
    stream->buf_counter = 0;
    stream->chunk_offset = 0;
    stream->chunk_len = 0;
    stream->total_size = 0;
    stream->active = 1;
    stream->cd_handle = cdrom_open(stream->name);

    if (stream->ctos_data != NULL) {
        res_remove(stream->ctos_data[-1]);
        stream->ctos_data = NULL;
    }

    stream->file_size = cdrom_file_size(stream->cd_handle);
    stream->read_offset = 0;
    stream->paused = 0;
}
