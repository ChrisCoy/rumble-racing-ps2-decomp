/* @orig func_00109E28 0x00109E28 */
#include "ps2types.h"
extern s32 _DisableIntc(s32 cause);
/**
 * DisableIntc - libkernel wrapper: _DisableIntc(cause) (syscall 0x15) with interrupts disabled around it; keeps the
 * caller's EIE state. Used by sceGsResetGraph.
 * @orig func_00109E28
 */
s32 DisableIntc(s32 cause) {
    u32 eie = ps2_mfc0_status() & 0x10000u;
    if (eie) ps2_di();
    s32 ret = _DisableIntc(cause);
    ps2_sync_l();
    if (eie) ps2_ei();
    return ret;
}
