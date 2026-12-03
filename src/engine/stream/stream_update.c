/* @orig func_001263D0 0x001263D0 */
#include "ps2types.h"

/* Callee declarations */
extern void stream_chunk_release_drain(void);
extern void stream_speech_abort(void);
extern void stream_music_start(s32 param_1);

/* Global variables ($gp-relative) */
extern s32 D_001EF9B8; /* -0x1d38($gp) */
extern s32 D_001F22C0; /*  0x0bd0($gp) */
extern u8  D_001EF9C4; /* -0x1d2c($gp) */
extern s32 D_001EF9C0; /* -0x1d30($gp) */
extern s32 D_001EF9DC; /* -0x1d14($gp) */
extern u8  D_001EFAB4[]; /* -0x1c3c($gp), base of stride 0xd8 struct/array */
extern s8  D_001F2145; /*  0x0a55($gp) */
extern s32 D_001EF9B4; /* -0x1d3c($gp) */
extern u8  D_001EF774; /* -0x1f7c($gp) */
extern u8  D_001EF9F0[]; /* -0x1d00($gp), base of stride 0xd8 struct/array */

/*
 * func_001263D0
 *
 * Checks active state against a limit, clears state flags, updates an entry
 * in an indexed structure table (element size 0xd8 / 216 bytes), and conditionally
 * triggers func_001262C0.
 */
void stream_update(void)
{
    s32 index;
    s32 offset;

    stream_chunk_release_drain();

    if (D_001EF9B8 != 0 && D_001EF9B8 < D_001F22C0) {
        D_001EF9B8 = 0;
        stream_speech_abort();

        if (D_001EF9C4 & 0x40) {
            D_001EF9C4 = 0;
            D_001EF9C0 = -1;
        }

        index = D_001EF9DC;
        /* index * 216: ((index * 8 + index) * 4 - (index * 9)) * 8 = index * 27 * 8 = index * 216 (0xd8) */
        offset = index * 0xd8;
        D_001EFAB4[offset] = 5;

        if (D_001F2145 == -1 || D_001EF9B4 != 0) {
            if (D_001EF774 == 2 || D_001EF774 == 0) {
                D_001EF9F0[offset] = 1;
                stream_music_start(1); /* $a0 = 1 */
            }
        }
    }
}
