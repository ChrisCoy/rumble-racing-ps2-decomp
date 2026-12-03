/* @orig func_00109F60 0x00109F60 */
#include "ps2types.h"
extern s32 _EnableDmac(s32 ch);
/**
 * EnableDmac - libkernel wrapper: _EnableDmac(ch) (syscall 0x16) with interrupts disabled around it; keeps the
 * caller's EIE state. Callers: libsif, libmpeg, gs_ot_init (VIF1 channel).
 * @orig func_00109F60
 */
s32 EnableDmac(s32 ch) {
    u32 eie = ps2_mfc0_status() & 0x10000u;
    if (eie) ps2_di();
    s32 ret = _EnableDmac(ch);
    ps2_sync_l();
    if (eie) ps2_ei();
    return ret;
}
