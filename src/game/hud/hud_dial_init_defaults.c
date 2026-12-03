#include "ps2types.h"

struct HudDialDefaults {
    u8 pad0[0x5b0];
    f32 start_scale; /* 0x5b0 */
    f32 end_scale;   /* 0x5b4 */
    u8 pad5b8[0x8];
    f32 duration;    /* 0x5c0 */
};

/*
 * hud_dial_init_defaults (@orig func_001D4D10)
 *
 * Sets the default popup animation scale (0.7 -> 1.4) and duration (0.5s)
 * on a HUD dial widget.
 */
void hud_dial_init_defaults(struct HudDialDefaults *dial)
{
    dial->duration = 0.5f;
    dial->start_scale = 0.7f;
    dial->end_scale = 1.4f;
}
