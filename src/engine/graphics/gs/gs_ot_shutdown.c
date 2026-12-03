/* @orig func_0012C120 0x0012C120 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/* Extern declarations */
extern void DisableDmac(s32 arg0); /* func_00109EF8 */
extern void RemoveDmacHandler(s32 arg0, s32 arg1);
extern void heap_free(s32 arg0);

extern s32 g_gs_ot_dmac_handler;
extern GsOtMgr *g_gs_ot;

/**
 * gs_ot_shutdown - undo gs_ot_init: when the VIF1 DMAC handler was registered (id >= 0) disable it (DisableDmac(1))
 * and RemoveDmacHandler(1, id), then heap_free the manager's single allocation (mgr->layers is its start).
 * @orig func_0012C120
 */
void gs_ot_shutdown(void) {
    if (g_gs_ot_dmac_handler >= 0) {
        DisableDmac(1);
        RemoveDmacHandler(1, g_gs_ot_dmac_handler);
    }
    heap_free((s32)g_gs_ot->layers);
}
