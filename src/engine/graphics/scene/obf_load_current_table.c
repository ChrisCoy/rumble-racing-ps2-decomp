/* @orig func_0012C830 0x0012C830 */
#include "ps2types.h"

extern u32 tex_table_current(void); /* func_00164360 */
extern u32 obf_load_tree(u32 value, u32 extra); /* func_0012C860 */

/* Fetches the current value from func_00164360 and passes it, together with
 * *ptr, to func_0012C860(*ptr, value), returning its result. */
u32 obf_load_current_table(u32 *ptr)
{
    u32 value = tex_table_current();

    return obf_load_tree(*ptr, value);
}
