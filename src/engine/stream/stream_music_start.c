/* @orig func_001262C0 0x001262C0 */
#include "ps2types.h"

typedef struct StreamSlot {
    u8 pad_00[0x08];
    s32 read_offset;      /* 0x08 */
    s32 unk_0C;           /* 0x0C */
    u8 paused;            /* 0x10 */
    u8 pad_11[0x0B];
    s32 chunk_offset;     /* 0x1C */
    s32 chunk_len;        /* 0x20 */
    s32 total_size;       /* 0x24 */
    u8 pad_28[0xB0];
} StreamSlot;
_Static_assert(sizeof(StreamSlot) == 0xD8, "StreamSlot size");

extern s32 D_001EF9DC;           /* active stream slot index */
extern StreamSlot D_001EF9E0[];  /* StreamSlot[2] */
extern u8 D_001EF9C4;
extern u8 D_001EF774;            /* VAGM music ring state */
extern u32 D_001EF770;           /* music prebuffer count */
extern s32 D_001EF76C;           /* current music block index */

extern s32 audio_get_ch2_volume(void); /* func_001AC550 */
extern s32 audio_get_music_enabled(void); /* func_001AC560 */
extern u8 stream_music_is_active(void); /* func_00126660 */
extern void audio_stop_music_stream(void); /* func_001AC6B0 */

/**
 * stream_music_start - arm the VAGM music stream ring and seek the active stream to the music track.
 *
 * When `check_vol` != 0, queries audio_get_ch2_volume(). If volume <= 0, no music section exists,
 * or the stream is not paused, stops music if active. Otherwise arms D_001EF774 (3 or 4), seeks
 * stream->read_offset, and unpauses the stream.
 * 7 callers.
 * @orig func_001262C0
 */
void stream_music_start(s32 check_vol) {
    s32 vol;
    StreamSlot *stream;

    if (check_vol == 0) {
        vol = 1;
    } else {
        vol = audio_get_ch2_volume();
    }

    stream = &D_001EF9E0[D_001EF9DC];

    if (stream->chunk_offset == 0 || vol <= 0 || stream->paused == 0) {
        if (audio_get_music_enabled() == 0) {
            if (stream_music_is_active() == 1) {
                audio_stop_music_stream();
            }
        }
    } else if ((D_001EF9C4 & 0x40) == 0) {
        if (D_001EF774 == 0) {
            D_001EF770 = 0;
            D_001EF774 = 3;
        } else {
            D_001EF774 = 4;
        }
        stream->read_offset = stream->total_size + stream->chunk_len + (D_001EF76C * 3) * 0x2000;
        stream->unk_0C = -1;
        stream->paused = 0;
    }
}
