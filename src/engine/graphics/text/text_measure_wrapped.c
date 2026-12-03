/* @orig func_0012B8B0 0x0012B8B0 */
#include "ps2types.h"
#include "engine/graphics/text.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern TextManager *g_text_manager;
extern s32 text_layout_wrapped(void *font, void *layout, s32 do_render, char *text);

/**
 * text_measure_wrapped - text_layout_wrapped on the current font and draw state with do_render = 0.
 * Returns the line-break count it reports (0 for a single line or an empty box); nothing is drawn.
 * @orig func_0012B8B0
 */
s32 text_measure_wrapped(char *text)
{
    TextManager *mgr = g_text_manager;
    s32 font_slot = mgr->state.font_slot;
    /* kept as two steps: `mgr->fonts[font_slot]` makes GCC split the 0xC base offset differently (not matching) */
    u8 **fonts = mgr->fonts;
    void *font = fonts[font_slot];
    return text_layout_wrapped(font, &mgr->state, 0, text);
}
