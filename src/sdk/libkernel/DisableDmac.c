/* @orig func_00109EF8 0x00109EF8 */
#include "ps2types.h"
extern s32 _DisableDmac(s32 ch);
/**
 * DisableDmac - libkernel wrapper: _DisableDmac(ch) (syscall 0x17) with interrupts disabled around it; keeps the
 * caller's EIE state. Callers: libsif, libmpeg, gs_ot_shutdown.
 * @orig func_00109EF8
 */
s32 DisableDmac(s32 ch) {
    u32 eie = ps2_mfc0_status() & 0x10000u;
    if (eie) ps2_di();
    s32 ret = _DisableDmac(ch);
    ps2_sync_l();
    if (eie) ps2_ei();
    return ret;
}
