#include "ps2types.h"

extern s32 D_00002938; /* IOP music ring in-flight count ($gp+0x2938) */

/* Returns the number of free slots (capacity 10) in the IOP music stream ring. */
s32 audio_iop_music_ring_free_slots(void)
{
    return 10 - D_00002938;
}
