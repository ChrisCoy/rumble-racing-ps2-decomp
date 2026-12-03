#include "ps2types.h"

typedef struct {
    f32 x, y, z, w;
} Vec4;

typedef struct {
    u32 active;
    u32 pad_04[3];
    Vec4 params;
} GfxScreenFxState;

extern GfxScreenFxState *D_001ED8EC;

/*
 * gfx_screen_fx_init (@orig func_001BF180)
 *
 * Resets screen FX state D_001ED8EC: clears active flag and sets default
 * overlay parameters to (0.1f, 0.1f, 0.0f, 1.0f).
 */
void gfx_screen_fx_init(void)
{
    GfxScreenFxState *s = D_001ED8EC;
    s->active = 0;
    s->params.x = 0.1f;
    s->params.y = 0.1f;
    s->params.z = 0.0f;
    s->params.w = 1.0f;
}
