/* @orig func_00173D30 0x00173D30 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void pad_poll_all(void);
extern s32 pad_get_buttons(s32 index);
extern u8 *pad_get_analog_data(s32 index);

/*
 * Globals accessed relative to $gp in original binary:
 * 0x0ae0($gp) -> D_001F21D0 (count)
 * 0x0bb0($gp) -> D_001F22A0 (array of pointers)
 */
extern s32 D_001F21D0;
extern void *D_001F22A0[];

/*
 * FUN_00173D30 (func_00173D30)
 *
 * Updates controller/device inputs for active entities/players.
 * Calls setup/query functions per entity, computes stick/button states with
 * deadzones and clamps, and records status flags.
 */
void race_poll_player_inputs(void)
{
    s32 i;

    pad_poll_all();

    for (i = 0; i < D_001F21D0; i++) {
        u8 *obj = (u8 *)D_001F22A0[i];
        u8 *slot = *(u8 **)(obj + 0x158);

        *(s32 *)(slot + 0x10) = *(s32 *)(slot + 0x0C);
        *(s32 *)(slot + 0x0C) = pad_get_buttons(i);

        u8 *dev = pad_get_analog_data(i);
        if (dev == NULL) {
            slot[4] = 0x80;
            slot[5] = 0x40;
            slot[6] = 0x80;
            slot[7] = 0x40;
            slot[3] = 0;
        } else {
            u8 val4 = dev[2];
            if (val4 >= 0x6C && val4 < 0x95) {
                val4 = 0x80;
            } else {
                if (val4 < 3) {
                    val4 = 0;
                } else if (val4 >= 0xFD) {
                    val4 = 0xFF;
                }
            }
            slot[4] = val4;

            u8 val5 = dev[3];
            if (val5 >= 0x6C && val5 < 0x95) {
                val5 = 0x80;
            } else {
                if (val5 < 3) {
                    val5 = 0;
                } else if (val5 >= 0xFD) {
                    val5 = 0xFF;
                }
            }

            u8 *sub = *(u8 **)(obj + 0xEC);
            if (sub == NULL || sub[0x6B0] == 0) {
                slot[5] = (u8)(val5 >> 1);
            } else {
                slot[5] = 0x40;
            }
            slot[6] = 0x80;

            u8 val7 = dev[1];
            if (val7 >= 0x6C && val7 < 0x95) {
                val7 = 0x80;
            } else {
                if (val7 < 3) {
                    val7 = 0;
                } else if (val7 >= 0xFD) {
                    val7 = 0xFF;
                }
            }
            slot[7] = (u8)(val7 >> 1);

            slot[3] = 0;
            if (slot[4] != 0x80 || (u8)(slot[5] << 1) != 0x80) {
                slot[3] |= 1;
            }
            if (slot[6] != 0x80 || (u8)(slot[7] << 1) != 0x80) {
                slot[3] |= 2;
            }
        }
    }
}
