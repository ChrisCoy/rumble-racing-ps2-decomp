/* @orig func_001B2FA0 0x001B2FA0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void race_finalize_standings(void);
extern void audio_play_ui_sfx(s32 arg0, s32 arg1);
extern void hud_draw_pause_menu(void);

/*
 * Global variables ($gp-relative and fixed RAM addresses)
 */
extern void *D_00000BB0[]; /* array of pointers at 0xbb0($gp) */
extern u8 D_00000AC2;      /* 0xac2($gp) */
extern u8 D_00000A40;      /* 0xa40($gp) */
extern u8 D_00000A41;      /* 0xa41($gp) */
extern u8 D_00000AF4;      /* 0xaf4($gp) */
extern u8 D_00000AC3;      /* 0xac3($gp) */
extern u8 D_00000AC4;      /* 0xac4($gp) */
extern u8 D_00228887;      /* lui 0x23, lb -0x7779($at) -> 0x00228887 */

/*
 * Controller / Menu input handling for two players/controllers.
 * Checks button presses and updates menu navigation state variables.
 */
void hud_pause_poll_input(void)
{
    s32 i;
    u8 *ptr;

    if (D_00000BB0[0] == NULL) {
        race_finalize_standings();
        return;
    }

    hud_draw_pause_menu();

    if (D_00000AC2 != 0) {
        return;
    }

    for (i = 0; i < 2; i++) {
        ptr = (u8 *)D_00000BB0[i];
        if (ptr != NULL) {
            u8 *input_data = *(u8 **)(ptr + 0x158);
            u32 btn_curr = *(u32 *)(input_data + 0x0C);
            u32 btn_prev = *(u32 *)(input_data + 0x10);
            s32 changed = 0;

            if ((btn_curr & 0x40) != 0 && (btn_prev & 0x40) == 0) {
                /* Button 0x40 pressed (e.g. Cross / Confirm) */
                if (D_00000A40 == 2) {
                    D_00000AF4 = 0x0B;
                    race_finalize_standings();
                    if (D_00000A41 == 1) {
                        D_00000AC4 = 1;
                    } else if (D_00000A41 == 0) {
                        D_00000AC3 = 1;
                    }
                } else if (D_00000A40 == 1) {
                    D_00000A40 = 0;
                } else if (D_00000A40 == 0) {
                    D_00000A40 = 1;
                }
                changed = 1;
            } else if (((btn_curr & 0x8000) != 0 && (btn_prev & 0x8000) == 0) ||
                       ((btn_curr & 0x2000) != 0 && (btn_prev & 0x2000) == 0)) {
                /* Left / Right / Directional toggle */
                if (D_00000A40 != 0) {
                    D_00000A40 = 3 - D_00000A40;
                    changed = 1;
                }
            } else if (((btn_curr & 0x1000) != 0 && (btn_prev & 0x1000) == 0) ||
                       ((btn_curr & 0x4000) != 0 && (btn_prev & 0x4000) == 0)) {
                /* Up / Down navigation */
                D_00000A40 = 0;
                if ((btn_curr & 0x1000) != 0) {
                    /* Up direction */
                    if (D_00000A41 == 2) {
                        D_00000A41 = 1;
                        changed = 1;
                    } else if (D_00000A41 == 1) {
                        D_00000A41 = (D_00228887 != 0) ? 2 : 0;
                        changed = 1;
                    } else if (D_00000A41 == 0) {
                        D_00000A41 = 2;
                        changed = 1;
                    }
                } else {
                    /* Down direction (0x4000) */
                    if (D_00000A41 == 2) {
                        D_00000A41 = (D_00228887 != 0) ? 0 : 1;
                        changed = 1;
                    } else if (D_00000A41 == 1) {
                        D_00000A41 = 2;
                        changed = 1;
                    } else if (D_00000A41 == 0) {
                        D_00000A41 = 1;
                        changed = 1;
                    }
                }
            }

            if (changed) {
                audio_play_ui_sfx(0x22, -1);
            }
        }
    }
}
