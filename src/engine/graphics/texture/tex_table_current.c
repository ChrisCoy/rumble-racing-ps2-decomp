/* @orig func_00164360 0x00164360 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern s32 g_tex_table;

/**
 * tex_table_current - the current texture table (see tex_table_select). Callers: obf_load_current_table, obf_load_tree, obf_parse_node.
 * @orig func_00164360
 */
s32 tex_table_current(void)
{
    return g_tex_table;
}
