/* @orig func_001B6800 0x001B6800 */
#include "ps2types.h"

#define AUDIO_IOP_MIN_FREE_BYTES  0x6D800
#define AUDIO_IOP_MUSIC_RING_SIZE 0x3C000
#define AUDIO_IOP_VAGB_RING_SIZE  0x18000
#define AUDIO_IOP_SPEECH_RING_SIZE 0x12000
#define AUDIO_IOP_TOTAL_RING_SIZE (AUDIO_IOP_MUSIC_RING_SIZE + AUDIO_IOP_VAGB_RING_SIZE + AUDIO_IOP_SPEECH_RING_SIZE)

extern u32 D_001F4028; /* music ring write cursor */
extern u32 D_001F402C; /* music ring count */
extern u32 D_001F4030; /* music ring IOP base */
extern u32 D_001F4034; /* VAGB ring write cursor */
extern u32 D_001F4038; /* VAGB ring count */
extern u32 D_001F403C; /* VAGB ring IOP base */
extern u32 D_001F4040; /* speech ring write cursor */
extern u32 D_001F4044; /* speech ring count */
extern u32 D_001F4048; /* speech ring IOP base */
extern u32 D_001F404C; /* reserved front bytes */
extern u32 D_001F4050; /* allocated from top of IOP heap */
extern u32 D_001F4054; /* IOP heap base */
extern u32 D_001F4058; /* IOP heap size */

/* Carves music (0x3C000), VAGB (0x18000), and speech (0x12000) rings from the top of the IOP audio heap. */
void audio_iop_alloc_stream_rings(void) {
    u32 heap_size = D_001F4058;
    u32 top_used = D_001F4050;
    u32 front_used = D_001F404C;

    if ((heap_size - top_used) - front_used >= AUDIO_IOP_MIN_FREE_BYTES) {
        u32 heap_end = D_001F4054 + heap_size;

        D_001F4028 = 0;
        D_001F402C = 0;
        D_001F4050 = top_used + AUDIO_IOP_TOTAL_RING_SIZE;
        D_001F4030 = (heap_end - top_used) - AUDIO_IOP_MUSIC_RING_SIZE;
        D_001F403C = (heap_end - (top_used + AUDIO_IOP_MUSIC_RING_SIZE)) - AUDIO_IOP_VAGB_RING_SIZE;
        D_001F4034 = 0;
        D_001F4038 = 0;
        D_001F4040 = 0;
        D_001F4048 = (heap_end - (top_used + AUDIO_IOP_MUSIC_RING_SIZE + AUDIO_IOP_VAGB_RING_SIZE)) - AUDIO_IOP_SPEECH_RING_SIZE;
        D_001F4044 = 0;
    }
}
