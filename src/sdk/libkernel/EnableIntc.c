/* @orig func_00109E90 0x00109E90 */
#include "ps2types.h"
extern s32 _EnableIntc(s32 cause);
/**
 * EnableIntc - libkernel wrapper: _EnableIntc(cause) (syscall 0x14) with interrupts disabled around it; keeps the
 * caller's EIE state.
 * @orig func_00109E90
 */
s32 EnableIntc(s32 cause) {
    u32 eie = ps2_mfc0_status() & 0x10000u;
    if (eie) ps2_di();
    s32 ret = _EnableIntc(cause);
    ps2_sync_l();
    if (eie) ps2_ei();
    return ret;
}
