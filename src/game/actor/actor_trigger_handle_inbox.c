/* @orig func_001BD470 0x001BD470 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void script_eval(const char *str, s32 param_2, s32 param_3, void *obj); /* func_00126AD0 */
extern void actor_inbox_remove(void *obj, s32 index); /* func_0016C9F0 */

/*
 * func_001BD470
 *
 * Iterates up to 4 times over 2-byte command pairs starting at offset 0xb8.
 * Byte 0 is command type ('z', 'y', 'x'), Byte 1 is an argument value.
 * Performs corresponding state updates on the object and triggers callbacks.
 */
void actor_trigger_handle_inbox(u8 *obj) {
    s32 i;
    u8 *cmd = obj + 0xb8;

    /* the removal shifts the next command into slot i: only an unknown command advances */
    for (i = 0; i < 4; ) {
        u8 type = cmd[0];
        u8 val;

        if (type == 0) {
            return;
        }

        val = cmd[1];
        if (type == 0x7a) { /* 'z' */
            if (val == 0) {
                obj[0xec] |= 0x10;
            } else {
                obj[0xec] &= ~0x10;
                if ((obj[0xec] & 0x20) != 0) {
                    char *str = *(char **)(obj + 0xe4);
                    if (str != NULL && *str != '\0') {
                        script_eval(str, 0, -1, obj);
                    }
                }
            }
            actor_inbox_remove(obj, i);
        } else if (type == 0x79) { /* 'y' */
            obj[0xed] = val;
            actor_inbox_remove(obj, i);
        } else if (type == 0x78) { /* 'x' */
            *(u16 *)(obj + 0xee) = val;
            actor_inbox_remove(obj, i);
        } else {
            i++;
            cmd += 2;
        }
    }
}
