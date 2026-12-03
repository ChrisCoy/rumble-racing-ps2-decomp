/* @orig func_001ACBD0 0x001ACBD0 */
#include "ps2types.h"

#define AUDIO_ENGINE_SLOT_COUNT (*(volatile s8 *)(ps2_gp + 0x1F2C))

/**
 * audio_engine_slot_alloc - allocate the next engine audio-bank slot index (0..9), or -1 if full.
 *
 * Called by RR_HandleAudioBank when unpacking a 'Ceng' chunk.
 * @orig func_001ACBD0
 */
s8 audio_engine_slot_alloc(void) {
    s8 count = AUDIO_ENGINE_SLOT_COUNT;
    if (count < 10) {
        AUDIO_ENGINE_SLOT_COUNT = count + 1;
        return count;
    }
    return -1;
}
