/* @orig func_001B7BA0 0x001B7BA0 */
#include "ps2types.h"
#include "engine/video/mpeg.h"

extern s32 mpeg_bs_ring_count(u32 ring_offset);
extern void audio_pump_speech_stream(void);

/* Blocks while pumping the speech stream until at least 64 bitstream chunks are buffered. */
void mpeg_wait_bs_buffered(u32 ring_offset)
{
    while (mpeg_bs_ring_count(ring_offset) < MPEG_BS_PREBUFFER_MIN) {
        audio_pump_speech_stream();
    }
}
