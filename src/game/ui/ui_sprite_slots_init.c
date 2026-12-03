/* @orig func_0019FAB0 0x0019FAB0 */
#include "ps2types.h"

/*
 * External symbols at known memory addresses.
 * Note: D_0023F780, D_00239780, D_00233780 are global arrays/buffers.
 * The first loop initializes 40 entries of a 0x24-byte structure starting at $gp + 0x1440.
 */
extern u8 D_0023F780[];
extern u8 D_00239780[];
extern u8 D_00233780[];

/*
 * FUN_0019fab0 / func_0019FAB0
 *
 * Initializes track/terrain or grid data structures:
 * 1. Clears 40 elements (size 0x24) of a struct at gp-relative offset 0x1440.
 * 2. Initializes a 17x17 grid of data points at 0x0023F780, 0x00239780, and 0x00233780
 *    with 1.0f (0x3F800000) default coefficients for internal 16x16 nodes.
 */
void ui_sprite_slots_init(void) {
    u8 *gp = (u8 *)ps2_gp;
    u8 *gp_entry;
    s32 i;
    s32 j;

    gp_entry = gp + 0x1440;
    for (i = 0; i < 40; i++) {
        *(u8 *)(gp_entry) = 0;
        *(u32 *)(gp_entry + 0x20) = 0;
        gp_entry += 0x24;
    }

    for (i = 0; i < 17; i++) {
        u8 *p_f780 = &D_0023F780[i * 8];
        u8 *p_9780 = &D_00239780[i * 0x60];
        u8 *p_3780 = &D_00233780[i * 0x60];

        for (j = 0; j < 17; j++) {
            *(f32 *)(p_f780 + 4) = 1.0f;
            *(u32 *)(p_f780 + 0) = 0;

            if (i < 16 && j < 16) {
                *(f32 *)(p_9780 + 0x08) = 1.0f;
                *(f32 *)(p_9780 + 0x0C) = 1.0f;
                *(f32 *)(p_9780 + 0x18) = 1.0f;
                *(f32 *)(p_9780 + 0x1C) = 1.0f;
                *(f32 *)(p_9780 + 0x28) = 1.0f;
                *(f32 *)(p_9780 + 0x2C) = 1.0f;
                *(f32 *)(p_9780 + 0x38) = 1.0f;
                *(f32 *)(p_9780 + 0x3C) = 1.0f;
                *(f32 *)(p_9780 + 0x48) = 1.0f;
                *(f32 *)(p_9780 + 0x4C) = 1.0f;
                *(f32 *)(p_9780 + 0x58) = 1.0f;
                *(f32 *)(p_9780 + 0x5C) = 1.0f;

                *(f32 *)(p_3780 + 0x0C) = 1.0f;
                *(f32 *)(p_3780 + 0x1C) = 1.0f;
                *(f32 *)(p_3780 + 0x2C) = 1.0f;
                *(f32 *)(p_3780 + 0x3C) = 1.0f;
                *(f32 *)(p_3780 + 0x4C) = 1.0f;
                *(f32 *)(p_3780 + 0x5C) = 1.0f;
            }

            p_f780 += 0x88;
            p_9780 += 0x600;
            p_3780 += 0x600;
        }
    }
}
