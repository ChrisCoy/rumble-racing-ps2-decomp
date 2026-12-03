/* @orig func_00127410 0x00127410 */
#include "ps2types.h"

typedef struct ScriptEventSlot {
    u32 count;
    u32 _pad_04[4];
} ScriptEventSlot;

extern ScriptEventSlot *D_001f0180;

/* Sets the remaining trigger count of script event `index` when message key == 0x7E. */
void script_event_set_count(s32 index, s32 msg_key, u32 count) {
    if (msg_key == 0x7e) {
        D_001f0180[index].count = count;
    }
}
