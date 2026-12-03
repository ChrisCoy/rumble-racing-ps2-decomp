/* @orig func_00164530 0x00164530 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern TexSlot **g_tex_table;

/**
 * tex_bank_get - the texture bank handle stored in slot `index` of the current table (TexSlot.bank). 26 callers.
 * @orig func_00164530
 */
u32 tex_bank_get(s32 index) {
    return (*g_tex_table)[index].bank;
}
