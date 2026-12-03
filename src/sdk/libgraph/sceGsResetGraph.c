/* @orig func_001000C0 0x001000C0 */
#include "ps2types.h"

/* Callee prototypes */
extern void *gs_get_graph_state(void);
extern void GsPutIMR(u32 imr);
extern void DisableIntc(s32 cause);
extern void RemoveIntcHandler(s32 cause, s32 handler_id);
extern void SetGsCrt(s16 inter, s16 omode, s16 ffmode);

struct GsState {
    s16 interlace;     /* 0x00 */
    s16 omode;         /* 0x02 */
    s16 field;         /* 0x04 */
    s16 rev;           /* 0x06 */
    s32 handler_active;/* 0x08 */
    s32 handler_id;    /* 0x0C */
};

/**
 * func_001000C0 - sceGsResetGraph
 * Resets the Graphics Synthesizer (GS) and initializes video mode settings.
 *
 * Mode 0: Full reset, reads GS CSR revision, resets IMR, disables active VBlank handler,
 *         and configures CRT mode via SetGsCrt (func_00108FA0).
 * Mode 1: Soft reset writing 0x100 to GS CSR.
 */
void sceGsResetGraph(s32 mode_in, s32 interlace_in, s32 omode_in, s32 ffmode_in) {
    s16 mode = (s16)mode_in;
    s16 interlace = (s16)interlace_in;
    s16 omode = (s16)omode_in;
    s16 ffmode = (s16)ffmode_in;
    if (mode == 0) {
        struct GsState *state = (struct GsState *)gs_get_graph_state();
        u64 csr;

        ps2_sd64(0x12001000, 0x200);
        state->interlace = interlace;
        csr = ps2_ld64(0x12001000);
        state->omode = omode;
        state->rev = (s16)((csr >> 16) & 0xFF);
        GsPutIMR(0xFF00);
        state->field = (ffmode != 0);

        if (state->handler_active != 0) {
            DisableIntc(2);
            RemoveIntcHandler(2, state->handler_id);
            state->handler_id = 0;
            state->handler_active = 0;
        }

        SetGsCrt(interlace & 1, omode & 0xFF, ffmode & 1);
        return;
    }

    if (mode == 1) {
        ps2_sd64(0x12001000, 0x100);
    }
}
