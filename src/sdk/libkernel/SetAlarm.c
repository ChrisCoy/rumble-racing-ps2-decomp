/* @orig func_00109FC8 0x00109FC8 */
#include "ps2types.h"
extern s32 _SetAlarm(u32 usec, void *callback, s32 semaId); /* func_00109120 */
s32 SetAlarm(u32 usec, void *callback, s32 semaId) {
    u32 eie = ps2_mfc0_status() & 0x10000u;
    if (eie) ps2_di();
    s32 ret = _SetAlarm(usec & 0xFFFFu, callback, semaId);
    ps2_sync_l();
    if (eie) ps2_ei();
    return ret;
}
