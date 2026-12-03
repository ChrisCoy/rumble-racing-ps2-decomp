#include "ps2types.h"

extern s32 D_00002950; /* IOP speech ring in-flight count ($gp+0x2950) */

/* Decrements the IOP speech ring in-flight block count if > 0. */
void audio_iop_speech_ring_dec(void)
{
    if (D_00002950 > 0) {
        D_00002950--;
    }
}
