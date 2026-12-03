/* @orig func_00164570 0x00164570 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern TexSlot *g_tex_table; /* D_001EAC04 */

/**
 * tex_slot_set_base - set TexSlot.base of slot `index`. Callers: RR_HandleO3d (slot 2 = the car index), func_0017ED20, func_001A6E00.
 * @orig func_00164570
 */
void tex_slot_set_base(s32 index, u32 value) {
    (*(TexSlot **)g_tex_table)[index].base = value;   /* double indirection via gp-0x6aec */
}
