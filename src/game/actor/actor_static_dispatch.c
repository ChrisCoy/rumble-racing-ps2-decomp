/* @orig func_00153F90 0x00153F90 */
#include "ps2types.h"

/*
 * Dispatch / message handler for an entity or subsystem.
 * Handles operation codes 0..9 via a jump table:
 *  - default / out-of-range: calls func_0016D0A0()
 *  - case 1: returns 0x100
 *  - case 2: forwards to func_00153F30
 *  - case 8: conditional assignment to param_2->field_F0 based on param_3 and a lookup table
 *  - cases 0, 3, 4, 5, 6, 7, 9: return 0
 */

extern s32 actor_static_init(void *a0, void *a1, s32 a2);
extern s32 actor_base_dispatch(u32 cmd, void *obj, void *arg3, s32 flag);

s32 actor_static_dispatch(u32 op, void *param_2, void *param_3, s32 param_4) {
    u8 code = (u8)op;

    switch (code) {
        case 1:
            return 0x100;

        case 2:
            return actor_static_init(param_2, param_3, param_4);

        case 8: {
            if (param_3 != NULL) {
                void *sub = *(void **)((u8 *)param_2 + 0xEC);
                s32 index = *(s32 *)((u8 *)sub + 0x5D8);

                if (index >= 0) {
                    s32 entry = *(s32 *)((u8 *)0x001F1CA4 + index * 0x14);
                    if (entry != 0 && entry == *(s32 *)((u8 *)param_3 + 0xA8)) {
                        return 0;
                    }
                }
                if (*(u8 *)((u8 *)param_3 + 0xC6) != 8) {
                    *(void **)((u8 *)param_2 + 0xF0) = param_3;
                }
            }
            return 0;
        }

        case 0:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
            return 0;

        default:
            return actor_base_dispatch(op, param_2, param_3, param_4);   /* a0-a3 passed straight through */
    }
}
