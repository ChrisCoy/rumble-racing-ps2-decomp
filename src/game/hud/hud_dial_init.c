#include "ps2types.h"

struct HudDial {
    u8 pad_000[0x610];
    u8 active_count;  /* 0x610 */
    u8 pad_611[0x1B];
    u32 step_radius;  /* 0x62C (0.037f bits) */
    u8 pad_630[0xC];
    f32 scale;        /* 0x63C */
};

extern void hud_dial_bind_texture(void *dial, s32 tex_u, s32 tex_v, f32 radius); /* func_001D4BC0 */
extern void hud_dial_build_geometry(struct HudDial *dial);                       /* func_001D4D40 */
extern void hud_dial_init_defaults(struct HudDial *dial);                        /* func_001D4D10 */

/*
 * hud_dial_init (@orig func_001D4F10)
 *
 * Initializes a 12-segment HUD dial widget at `scale`: binds texture
 * (0x550, 0x3D0) with radius 0.037f, builds circular geometry, sets defaults,
 * and zeroes active_count.
 */
void hud_dial_init(struct HudDial *dial, f32 scale)
{
    dial->scale = scale;
    dial->step_radius = 0x3D178D50;
    hud_dial_bind_texture(dial, 0x550, 0x3D0, 0.037f);
    hud_dial_build_geometry(dial);
    hud_dial_init_defaults(dial);
    dial->active_count = 0;
}
