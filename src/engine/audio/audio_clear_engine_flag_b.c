#include "ps2types.h"

/* Clears audio engine preview flag B at D_001F31CC ($gp+0x1ADC). */
void audio_clear_engine_flag_b(void)
{
    GP32(0x1adc) = 0;
}
