/* @orig func_00164350 0x00164350 */
#include "ps2types.h"
#include "engine/resource/res.h"

/**
 * tex_table_select - make `value` the current texture table (g_tex_table / g_tex_table, $gp-0x6AEC).
 * obf_parse_node selects the table of the resource it is parsing and restores the previous one afterwards.
 * @orig func_00164350
 */
void tex_table_select(u32 value)
{
    GP32(-0x6aec) = value;
}
