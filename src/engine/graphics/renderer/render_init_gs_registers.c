/* @orig func_0012D610 0x0012D610 */
#include "ps2types.h"
#include "engine/graphics/render.h"

extern RenderState *g_render_state; /* D_001E9BA0 */

/**
 * render_init_gs_registers - store the GS register ADDRESS half of every GS register shadow entry (the data halves are
 * filled in later by the state setters).
 *   misc_regs: PRMODE (0x1B), PRMODECONT (0x1A), TEXA (0x3B), BITBLTBUF (0x50), TRXDIR (0x53), TRXPOS (0x51), TRXREG (0x52)
 *   per drawing context i (0 = the _1 registers, 1 = the _2 registers; +i on every address): ALPHA 0x42, SCISSOR 0x40,
 *   ZBUF 0x4E (its data word starts as zbuf_word), FBA 0x4A, TEST 0x47, FRAME 0x4C, XYOFFSET 0x18, CLAMP 0x08,
 *   MIPTBP1 0x34, TEX0 0x06, TEX1 0x14.
 * Called by render_init.
 * @orig func_0012D610
 */
void render_init_gs_registers(void)
{
    u8 *base = (u8 *)g_render_state;
    s32 i;
    u32 off;
    g_render_state->misc_regs[0].reg = GS_REG_PRMODE;
    g_render_state->misc_regs[1].reg = GS_REG_PRMODECONT;
    g_render_state->misc_regs[2].reg = GS_REG_TEXA;
    g_render_state->misc_regs[3].reg = GS_REG_BITBLTBUF;
    g_render_state->misc_regs[4].reg = GS_REG_TRXDIR;
    g_render_state->misc_regs[5].reg = GS_REG_TRXPOS;
    g_render_state->misc_regs[6].reg = GS_REG_TRXREG;
    off = 0;
    for (i = 0; i < 2; i++) {
        GsContextShadow *c = (GsContextShadow *)(base + off + __builtin_offsetof(RenderState, contexts));
        c->alpha.reg = (s64)(i + GS_REG_ALPHA_1);
        c->scissor.reg = (s64)(i + GS_REG_SCISSOR_1);
        c->zbuf.reg = (s64)(i + GS_REG_ZBUF_1);
        *(u32 *)&c->zbuf.data = g_render_state->zbuf_word;
        c->fba.reg = (s64)(i + GS_REG_FBA_1);
        c->test.reg = (s64)(i + GS_REG_TEST_1);
        c->frame.reg = (s64)(i + GS_REG_FRAME_1);
        c->xyoffset.reg = (s64)(i + GS_REG_XYOFFSET_1);
        c->clamp.reg = (s64)(i + GS_REG_CLAMP_1);
        c->miptbp1.reg = (s64)(i + GS_REG_MIPTBP1_1);
        c->tex0.reg = (s64)(i + GS_REG_TEX0_1);
        c->tex1.reg = (s64)(i + GS_REG_TEX1_1);
        off += 0xc0;
    }
}
