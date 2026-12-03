/* @orig func_001B67D0 0x001B67D0 */
#include "ps2types.h"

typedef struct AudioIopStreamRings {
    u32 music_base;  /* +0x00: D_001F4030 */
    u32 _pad_04[2];
    u32 vagb_base;   /* +0x0C: D_001F403C */
    u32 _pad_10[2];
    u32 speech_base; /* +0x18: D_001F4048 */
    u32 _pad_1C;
    u32 heap_used;   /* +0x20: D_001F4050 */
} AudioIopStreamRings;

extern AudioIopStreamRings D_001F4030;

/* Resets the IOP audio stream ring base addresses and heap usage counter. */
void audio_iop_reset_stream_ptrs(void) {
    D_001F4030.heap_used = 0;
    D_001F4030.music_base = 0;
    D_001F4030.vagb_base = 0;
    D_001F4030.speech_base = 0;
}
