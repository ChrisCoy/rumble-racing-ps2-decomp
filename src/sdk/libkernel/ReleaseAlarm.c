/* @orig func_0010A038 0x0010A038 */
#include "ps2types.h"
extern s32 _ReleaseAlarm(s32 id);
/**
 * ReleaseAlarm - libkernel wrapper: runs the _ReleaseAlarm syscall (0x19) with interrupts disabled, restoring the
 * caller's interrupt-enable state afterwards. Pairs with SetAlarm.
 * @orig func_0010A038
 */
s32 ReleaseAlarm(s32 id) {
    u32 eie = ps2_mfc0_status() & 0x10000u;
    if (eie) ps2_di();
    s32 ret = _ReleaseAlarm(id);
    ps2_sync_l();
    if (eie) ps2_ei();
    return ret;
}
