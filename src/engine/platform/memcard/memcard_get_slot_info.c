/* @orig func_001C4CA0 0x001C4CA0 */
#include "ps2types.h"

extern s32 D_001F4B98;   /* memcard subsystem initialized flag */
extern u8 D_00245410[];  /* memcard state block (20-byte slot info table at +0x878) */

/* Returns the 20-byte memory card slot info entry for (port in 0..1, slot == 0), or NULL. */
void *memcard_get_slot_info(s32 port, s32 slot)
{
    if (D_001F4B98 != 1) {
        return NULL;
    }

    if (port < 0 || port >= 2) {
        return NULL;
    }

    if (slot < 0 || slot > 0) {
        return NULL;
    }

    {
        s32 offset1 = (port * 4 + port) * 4;
        u8 *base = D_00245410 + offset1;
        s32 offset2 = (slot * 4 + slot) * 4;
        return (void *)(base + offset2 + 0x878);
    }
}
