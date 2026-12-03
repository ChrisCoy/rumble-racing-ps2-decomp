/* @orig func_0012B800 0x0012B800 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager; /* D_001E9AB0 */

/**
 * text_set_aspect - set draw-state unk_80 and aspect (manager + 0xBC / 0xC0). aspect is the vertical factor
 * text_render_string multiplies the draw area height and the GS Y offset with (0.5 = the default, half-height field
 * output; 1.0 for full height); unk_80 is copied into queued entries by text_draw but nothing reads it back.
 * Callers: 001B8B80 (1.0, 1.0) and 001B8EA0 (1.0, 0.5).
 * @orig func_0012B800
 */
void text_set_aspect(f32 unk_80, f32 aspect)
{
    TextManager *mgr = g_text_manager;
    mgr->state.unk_80 = unk_80;
    mgr->state.aspect = aspect;
}
