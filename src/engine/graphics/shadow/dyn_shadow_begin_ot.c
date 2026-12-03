/* @orig func_001B4640 0x001B4640 */
#include "ps2types.h"

extern u8 *D_001ED0E0;
extern void gs_ot_select_layer(s32 param);
extern void gs_ot_set_mode(u32 a0, f32 f12);

void dyn_shadow_begin_ot(void)
{
    gs_ot_select_layer(*(s32 *)(D_001ED0E0 + 0x510));
    gs_ot_set_mode(2, 0.0f);
}
