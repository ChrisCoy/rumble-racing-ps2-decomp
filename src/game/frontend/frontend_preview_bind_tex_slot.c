#include "ps2types.h"

extern s16 *D_001F28FC; /* frontend state manager (gp+0x120c) */
extern u8 D_001F30D0;   /* active preview streaming slot (gp+0x19e0) */
extern s32 tex_bank_get(s32 slot);                  /* func_00164530 */
extern void tex_slot_free(s32 slot);                /* func_00164550 */
extern void tex_slot_set_base(s32 base, u32 idx);   /* func_00164500 */

/*
 * frontend_preview_bind_tex_slot (@orig func_001A6E00)
 *
 * When the frontend is in a car-select screen (0x4B0, 0x6A4, 0x708) and the
 * active preview slot is waiting for textures (state==2, flag==0), frees any
 * previous texture bank in slot (2 + idx), binds it as base, and returns idx.
 */
s32 frontend_preview_bind_tex_slot(void)
{
    u8 *base;
    s16 screen_id;
    u8 idx;

    base = (u8 *)D_001F28FC;
    screen_id = *(s16 *)base;

    if (screen_id == 0x4B0 || screen_id == 0x6A4 || screen_id == 0x708) {
        idx = D_001F30D0;
        base += (u32)idx * 20;

        if (base[0x730] == 2 && base[0x72E] == 0) {
            if (tex_bank_get(idx + 2) != 0) {
                tex_slot_free(D_001F30D0 + 2);
            }
            tex_slot_set_base(2, D_001F30D0);
            return D_001F30D0;
        }
    }

    return -1;
}
