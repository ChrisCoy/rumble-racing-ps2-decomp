/* @orig func_00123540 0x00123540 */
#include "ps2types.h"

extern void strcpy(char *dst, const char *src);
extern s32 strlen(const char *str);
extern s32 cdrom_open(const char *path); /* func_001221A0 */
extern void cdrom_close(s32 handle); /* func_00122270 */
extern s32 cdrom_file_size(s32 handle); /* func_00122290 */

extern s32 D_001EF9DC;  /* -0x1d14($gp): active stream slot index */
extern u8 D_001EF64E;   /* non-zero = use ".AV2" extension instead of ".AV" */

typedef struct StreamSlot {
    s32 cd_handle;      /* 0x00 */
    s32 file_size;      /* 0x04 */
    s32 read_offset;    /* 0x08 */
    u8 pad_0C[4];       /* 0x0C */
    u8 paused;          /* 0x10 */
    u8 active;          /* 0x11 */
    u8 pad_12[2];       /* 0x12 */
    u16 buf_counter;    /* 0x14 */
    u8 pad_16[14];      /* 0x16 */
    s32 total_size;     /* 0x24 */
    u8 pad_28[108];     /* 0x28 */
    char name[64];      /* 0x94 */
    u8 pad_D4[4];       /* 0xD4 */
} StreamSlot;
_Static_assert(sizeof(StreamSlot) == 0xD8, "StreamSlot size");

extern StreamSlot D_001EF9E0[];

/**
 * stream_open_av - switch the active stream slot to its companion ".AV" / ".AV2" file.
 *
 * Replaces the last 5 characters of stream->name with ".AV" (or ".AV2" when D_001EF64E != 0),
 * closes the existing CD handle, opens the new file via cdrom_open, and resets read offsets.
 * Called by res_loader_poll on state 6 -> 7.
 * @orig func_00123540
 */
void stream_open_av(void)
{
    char path[64];
    StreamSlot *stream;
    s32 len;
    s32 handle;

    stream = &D_001EF9E0[D_001EF9DC];
    strcpy(path, stream->name);
    len = strlen(path);

    /* Extension replaces the last 5 characters of the path */
    path[len - 5] = '.';
    path[len - 4] = 'A';
    path[len - 3] = 'V';
    if (D_001EF64E == 0) {
        path[len - 2] = '\0';
    } else {
        path[len - 2] = '2';
        path[len - 1] = '\0';
    }

    cdrom_close(stream->cd_handle);
    stream->total_size = 0;
    stream->buf_counter = 0;
    stream->active = 1;

    handle = cdrom_open(path);
    stream->cd_handle = handle;
    stream->file_size = cdrom_file_size(stream->cd_handle);
    stream->read_offset = 0;
    stream->paused = 1;
}
