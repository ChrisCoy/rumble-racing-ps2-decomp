#include "ps2types.h"

/* Resets the IOP speech stream ring count ($gp+0x2950) and write index ($gp+0x2954). */
void audio_iop_speech_ring_reset(void)
{
    GP32(0x2950) = 0;
    GP32(0x2954) = 0;
}
