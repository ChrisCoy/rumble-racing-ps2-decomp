#include "ps2types.h"

extern s32 D_00002950; /* IOP speech ring in-flight count ($gp+0x2950) */

/* Returns the number of free slots (capacity 3) in the IOP speech stream ring. */
s32 audio_iop_speech_ring_free_slots(void)
{
    return 3 - D_00002950;
}
