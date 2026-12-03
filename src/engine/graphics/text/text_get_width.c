/* @orig func_0012B890 0x0012B890 */
#include "ps2types.h"
#include "engine/graphics/text.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern TextManager *g_text_manager;
extern f32 text_measure_width(u8 *font, u8 *ctx, const s8 *str);

/**
 * text_get_width - width of `str` for the current font and draw state, in screen-width units
 * (callers multiply by 512.0 for pixels, see text_get_width_px). Draws nothing.
 * @orig func_0012B890
 */
f32 text_get_width(const s8 *str)
{
    TextManager *mgr = g_text_manager;
    s32 font_slot = mgr->state.font_slot;
    /* kept as two steps: `mgr->fonts[font_slot]` makes GCC split the 0xC base offset differently (not matching) */
    u8 **fonts = mgr->fonts;
    u8 *font = fonts[font_slot];
    return text_measure_width(font, (u8 *)&mgr->state, str);
}
