/* @orig func_0016F260 0x0016F260 */
#include "ps2types.h"

typedef struct SceneVisModeHolder {
    u8  _pad_00[0x810];
    u32 mode; /* 0x810: visibility culling/draw mode */
} SceneVisModeHolder;

/* Sets the visibility table mode field at offset 0x810. */
void scene_vis_set_mode(SceneVisModeHolder *vis, u32 mode)
{
    vis->mode = mode;
}
