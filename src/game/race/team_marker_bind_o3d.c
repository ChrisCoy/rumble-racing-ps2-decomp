/* @orig func_001CD0F0 0x001CD0F0 */
#include "ps2types.h"

extern void *D_001EDAF0;
extern void obf_node_set_flags(void *node, s32 mask, s32 enable);
extern void render_obj_init(void *render_obj, void *o3d, u32 flags);

/* Binds a loaded 'o3d ' model to the team marker RenderObj and enables its material block. */
void team_marker_bind_o3d(void *o3d)
{
    u8 *marker;

    marker = (u8 *)D_001EDAF0;
    *(void **)(marker + 0xa0) = o3d;
    obf_node_set_flags(*(void **)(*(u8 **)(marker + 0xa0) + 0x10), 0x10, 1);

    marker = (u8 *)D_001EDAF0;
    render_obj_init(marker + 0x10, *(void **)(marker + 0xa0), 0);

    marker = (u8 *)D_001EDAF0;
    *(u8 **)(marker + 0x84) = marker + 0xb0;

    marker = (u8 *)D_001EDAF0;
    *(u32 *)(marker + 0x88) |= 2;
}
