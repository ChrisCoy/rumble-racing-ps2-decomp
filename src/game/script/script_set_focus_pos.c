/* @orig func_00126A90 0x00126A90 */
#include "ps2types.h"

extern s32 D_001F21D8;    /* script focus tracking enabled flag */
extern u32 D_001F20E0[4]; /* script focus world position (xyz, 1.0) */

/* Copies an actor/object's world position at +0x40 into the script focus vector, or clears it. */
void script_set_focus_pos(u8 *obj)
{
    if (D_001F21D8 == 0) {
        return;
    }

    if (obj != NULL) {
        const u32 *pos = (const u32 *)(obj + 0x40);
        D_001F20E0[0] = pos[0];
        D_001F20E0[1] = pos[1];
        D_001F20E0[2] = pos[2];
        D_001F20E0[3] = 0x3f800000u; /* 1.0f */
    } else {
        D_001F20E0[0] = 0;
        D_001F20E0[1] = 0;
        D_001F20E0[2] = 0;
        D_001F20E0[3] = 0;
    }
}
