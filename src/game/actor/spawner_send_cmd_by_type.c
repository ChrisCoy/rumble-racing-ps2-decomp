/* @orig func_00127940 0x00127940 */
#include "ps2types.h"

/*
 * func_00127940:
 * Iterates through a list of object pointers whose count is at *D_001F0188.
 * For each object where obj->sub->field_2c->type == target_type, calls func_001277F0(obj).
 */

extern void spawner_handle_cmd(void *obj, s32 cmd, s32 param);

extern void **D_001F0188;

void spawner_send_cmd_by_type(u32 target_type, s32 cmd, s32 param)
{
    void **list = D_001F0188;
    s32 count = *(s32 *)list;
    void ***entry = (void ***)(list + 1);

    while (count > 0) {
        void *obj = *entry;
        void *sub = *((void **)obj + 1);
        u8 *field_2c = (u8 *)*((void **)sub + 11);

        entry++;
        if (field_2c[0x1d] == target_type) {
            spawner_handle_cmd(obj, cmd, param);
        }
        count--;
    }
}
