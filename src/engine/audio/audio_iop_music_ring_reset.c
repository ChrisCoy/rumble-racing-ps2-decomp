#include "ps2types.h"

/* Resets the IOP music stream ring count ($gp+0x2938) and write index ($gp+0x293C). */
void audio_iop_music_ring_reset(void)
{
    GP32(0x2938) = 0;
    GP32(0x293C) = 0;
}
