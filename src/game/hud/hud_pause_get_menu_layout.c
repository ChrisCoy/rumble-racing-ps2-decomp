/* @orig func_001B1720 0x001B1720 */
#include "ps2types.h"

extern void strcpy(u64 dst, u32 src);

/**
 * Copies the pause menu header string (0x001E93B0 for mode 0, 0x001E93C0
 * otherwise) into `out_title` and outputs the menu item counts `(11, 7)` or `(8, 3)`.
 *
 * @orig func_001B1720
 */
void hud_pause_get_menu_layout(s32 mode, u32 out_title, s32 *out_total, s32 *out_visible)
{
    if (mode == 0) {
        strcpy(out_title, 0x001E93B0);
        *out_total = 11;
        *out_visible = 7;
    } else {
        strcpy(out_title, 0x001E93C0);
        *out_total = 8;
        *out_visible = 3;
    }
}
