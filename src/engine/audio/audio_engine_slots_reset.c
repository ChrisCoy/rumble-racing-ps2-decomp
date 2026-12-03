#include "ps2types.h"

/* Resets the next allocatable engine audio bank slot counter ($gp+0x1F2C) to 2. */
void audio_engine_slots_reset(void)
{
    GP8(0x1F2C) = 2;
}
