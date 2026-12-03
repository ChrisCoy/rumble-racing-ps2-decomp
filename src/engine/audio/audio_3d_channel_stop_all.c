#include "ps2types.h"
#include "engine/audio/audio_3d.h"

#define AUDIO_3D_ACTIVE_COUNT (GP32(0x1B08))
#define AUDIO_3D_ACTIVE_HEAD  ((AudioChNode *)GP32(0x1B00))

extern void audio_3d_channel_stop(u8 channel); /* func_001ADAF0 */

/* Stops every currently active 3D audio channel. */
void audio_3d_channel_stop_all(void)
{
    if (AUDIO_3D_ACTIVE_COUNT != 0) {
        AudioChNode *curr = AUDIO_3D_ACTIVE_HEAD;
        while (curr != NULL) {
            u8 slot = curr->slot;
            curr = curr->next;
            audio_3d_channel_stop(slot);
        }
    }
}
