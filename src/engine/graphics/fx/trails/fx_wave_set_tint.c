#include "ps2types.h"

extern u32 D_001EEF30[4];

/*
 * fx_wave_set_tint (@orig func_001D7630)
 *
 * Copies a 4-word tint/vector parameter into D_001EEF30[0..3].
 */
void fx_wave_set_tint(const u32 *src)
{
    D_001EEF30[0] = src[0];
    D_001EEF30[1] = src[1];
    D_001EEF30[2] = src[2];
    D_001EEF30[3] = src[3];
}
