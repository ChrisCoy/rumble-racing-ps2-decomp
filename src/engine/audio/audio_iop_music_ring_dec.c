#include "ps2types.h"

extern s32 D_00002938; /* IOP music ring in-flight count ($gp+0x2938) */

/* Decrements the IOP music ring in-flight block count if > 0. */
void audio_iop_music_ring_dec(void)
{
    if (D_00002938 > 0) {
        D_00002938--;
    }
}
