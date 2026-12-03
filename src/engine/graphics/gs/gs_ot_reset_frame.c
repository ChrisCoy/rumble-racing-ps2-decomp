/* @orig func_0012C160 0x0012C160 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/*
 * Callee declarations
 */
extern void gs_ot_init_frame_tags(void);
extern void gs_ot_select_layer(u32);
extern void gs_payload_reset(void);
extern void gs_ot_select_bin(void);

/* Global pointer structure / reference at 0x001E9AB4 */
extern GsOtMgr *g_gs_ot;

/**
 * gs_ot_reset_frame - make the current frame slot ready for new packets: rebuild its layer tags (gs_ot_init_frame_tags),
 * re-select the current layer, empty the payload buffer (gs_payload_reset) and re-select the bin (gs_ot_select_bin).
 * The R5900 prologue/epilogue show up in the stock disassembly as ext/xori.b; they are sw/lw of $ra.
 * @orig func_0012C160
 */
void gs_ot_reset_frame(void)
{
    gs_ot_init_frame_tags();
    gs_ot_select_layer(g_gs_ot->layer);
    gs_payload_reset();
    gs_ot_select_bin();
}
