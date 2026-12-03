#include "ps2types.h"

extern s32 D_00002944; /* IOP VAGB ring in-flight count ($gp+0x2944) */

/* Decrements the IOP VAGB ring in-flight block count if > 0. */
void audio_iop_vagb_ring_dec(void)
{
    if (D_00002944 > 0) {
        D_00002944--;
    }
}
