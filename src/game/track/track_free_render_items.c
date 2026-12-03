/* @orig func_0015FFC0 0x0015FFC0 */
#include "ps2types.h"

/*
 * func_0015FFC0:
 * Iterates through nested sets of pointers, invalidating entries by setting
 * offset +0x7f0 to -1 (0xFFFFFFFF) and decrementing a shared counter at
 * D_001E9BA0 + 0x580.
 *
 * Notice the original function saves and restores $ra and $s0 on the stack
 * (the byte opcodes at the beginning/end are R5900 sd/ld $ra, 0x10($sp) and
 * sd/ld $s0, 0x00($sp) which the disassembler misparsed).
 */

extern u8 *D_001F1D00;
extern u8 *g_render_state;
extern u8 *D_001F1D70[4];
extern u8 *D_001F1D80[4];
extern u8 *D_001F1D90[36];
extern u8 *D_001F1E20[36];

void track_free_render_items(void)
{
    s32 i;
    s32 j;
    s32 k;
    u8 **p1 = D_001F1E20;
    u8 **p2 = D_001F1D90;
    u8 **p3 = D_001F1D80;
    u8 **p4 = D_001F1D70;

    *(s32 *)(D_001F1D00 + 0x7f0) = -1;
    (*(s32 *)(g_render_state + 0x580))--;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            for (k = 0; k < 9; k++) {
                *(s32 *)(*p1 + 0x7f0) = -1;
                p1++;
                (*(s32 *)(g_render_state + 0x580))--;

                *(s32 *)(*p2 + 0x7f0) = -1;
                p2++;
                (*(s32 *)(g_render_state + 0x580))--;
            }

            *(s32 *)(*p3 + 0x7f0) = -1;
            p3++;
            (*(s32 *)(g_render_state + 0x580))--;

            *(s32 *)(*p4 + 0x7f0) = -1;
            p4++;
            (*(s32 *)(g_render_state + 0x580))--;
        }
    }
}
