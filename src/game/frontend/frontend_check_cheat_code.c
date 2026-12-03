/* @orig func_001A5010 0x001A5010 */
#include "ps2types.h"

extern void *ui_string_get(s32 id);
extern s32 strcmp(void *a, void *b);
extern void frontend_cheat_unlock_all(void);
extern void frontend_unlock_progress_to(s32 cup_idx);

extern u8 D_00228742[]; /* 36 x 3 car unlock flags (tiers 0..2) */
extern u8 D_00228743;   /* tier-1 global unlock flag */
extern u8 D_00228744;   /* tier-2 global unlock flag */

/* Checks an entered cheat password against the unlock-all, 14 cup, and 36 car cheat strings. */
void frontend_check_cheat_code(void *password)
{
    s32 i;
    void *code;

    code = ui_string_get(0x83e);
    if (strcmp(password, code) == 0) {
        frontend_cheat_unlock_all();
        return;
    }

    for (i = 0; i < 14; i++) {
        code = ui_string_get(i + 0x848);
        if (strcmp(password, code) == 0) {
            frontend_unlock_progress_to(i);
            return;
        }
    }

    for (i = 0; i < 36; i++) {
        code = ui_string_get(i + 0x85c);
        if (strcmp(password, code) == 0) {
            s32 offset = i * 3;

            D_00228742[offset] = 1;
            if (D_00228743 == 1) {
                D_00228742[offset + 1] = 1;
            }
            if (D_00228744 == 1) {
                D_00228742[offset + 2] = 1;
            }
            return;
        }
    }
}
