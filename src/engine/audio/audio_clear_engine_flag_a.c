#include "ps2types.h"

/* Clears audio engine preview flag A at D_001F31C8 ($gp+0x1AD8). */
void audio_clear_engine_flag_a(void)
{
    GP32(0x1ad8) = 0;
}
