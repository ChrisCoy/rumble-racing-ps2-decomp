/* @orig func_0019FA20 0x0019FA20 */
#include "ps2types.h"

extern u8 *D_001F28FC;

/**
 * ui_menu_init_items - initialize a stride-0x20 menu item array and set the initial cursor in D_001F28FC[8/9].
 *
 * 6 callers.
 * @orig func_0019FA20
 */
void ui_menu_init_items(u8 *items, s32 count)
{
    u8 *mgr = D_001F28FC;
    s32 i;
    for (i = 0; i < count; i++, items += 0x20) {
        if (*(s8 *)(items + 0x1D) != 0) {
            mgr[9] = (u8)i;
            mgr[8] = (u8)i;
        }
        if (items[0x18] == 2u) {
            *(u16 *)(items + 0x1A) = 10000u;
        } else {
            *(u16 *)(items + 0x1A) = 0u;
        }
    }
}
