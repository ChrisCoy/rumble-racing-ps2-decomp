/* @orig func_00164550 0x00164550 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern TexSlot *g_tex_table; /* D_001EAC04 */

/**
 * tex_slot_base - TexSlot.base of slot `index`: the first bank index of that slot's set. Caller: obf_parse_node.
 * @orig func_00164550
 */
u32 tex_slot_base(s32 index) {
    return (*(TexSlot **)g_tex_table)[index].base;   /* lw v1,-0x6aec(gp); lw v1,0(v1): double indirection */
}
