/* @orig func_001644A0 0x001644A0 */
#include "ps2types.h"

extern void tex_bank_free(void *bank); /* func_00128590 */
extern void **g_tex_table; /* D_001EAC04 */

/**
 * tex_slot_free - free the TexBank in g_tex_table slot `index` and clear the slot to NULL.
 *
 * 2 callers (func_001A6E00, func_001C5BF0).
 * @orig func_001644A0
 */
void tex_slot_free(s32 index)
{
    void **slot = (void **)((u8 *)*g_tex_table + index * 8);
    tex_bank_free(*slot);
    *slot = NULL;
}
