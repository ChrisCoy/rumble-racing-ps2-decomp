#include "ps2types.h"

/* Returns the number of in-flight blocks in the IOP music stream ring ($gp+0x2938). */
s32 audio_iop_music_ring_count(void)
{
    return (s32)GP32(0x2938);
}
