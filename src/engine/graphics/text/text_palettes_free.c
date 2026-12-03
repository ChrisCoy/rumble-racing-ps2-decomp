/* @orig func_00128FD0 0x00128FD0 */
#include "ps2types.h"

/*
 * Callee: gs_vram_free
 */
extern void gs_vram_free(void *arg0, u32 arg1);

/*
 * Global variable referenced via gp-relative addressing (-0x1490)
 * Address: gp - 0x1490
 */
extern u8 D_001F0260[];

/**
 * text_palettes_free - gs_vram_free(D_001F0260, handles[i]) for the three palette handles made by text_palettes_init.
 * Caller: text_manager_shutdown.
 * @orig func_00128FD0
 */
void text_palettes_free(u32 *values) {
    s32 i;

    for (i = 0; i < 3; i++) {
        gs_vram_free(D_001F0260, values[i]);
    }
}
