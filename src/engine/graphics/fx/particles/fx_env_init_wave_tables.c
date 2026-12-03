#include "ps2types.h"

extern u8 *D_001EDB28;   /* environment FX manager (-0x3bc8($gp)) */
extern f32 *D_001F2044;  /* 16384-entry sine LUT (gp+0x954) */

/*
 * fx_env_init_wave_tables (@orig func_001CEF50)
 *
 * Populates a 60-entry sine wave table (amplitude 0.01f) at D_001EDB28+0x31B0
 * and zeroes the 12x24 2D wave-grid state array at D_001EDB28+0x1FB0.
 */
void fx_env_init_wave_tables(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 60; i++) {
        f32 angle = ((f32)i * 6.2831855f) / 60.0f;
        s32 idx = (s32)(angle * 2607.5945f) & 0x3fff;
        *(f32 *)(D_001EDB28 + 0x31b0 + i * 4) = D_001F2044[idx] * 0.01f;
    }

    for (i = 0; i < 12; i++) {
        for (j = 0; j < 24; j++) {
            u8 *cell = D_001EDB28 + 0x1fb0 + i * 0xc0 + j * 8;
            *(u32 *)(cell + 0) = 0;
            *(u32 *)(cell + 4) = 0;
        }
    }
}
