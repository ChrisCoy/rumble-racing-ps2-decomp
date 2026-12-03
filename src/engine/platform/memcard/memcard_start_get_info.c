/* @orig func_001C3E30 0x001C3E30 */
#include "ps2types.h"

extern s32 sceMcGetInfo(s32 port, s32 slot, s32 *type, s32 *free_kb, s32 *format);

extern u32 D_00245410; /* async op in flight */
extern s32 D_00245414; /* active slot */
extern s32 D_00245418; /* active port */
extern s32 D_00245420; /* out card type */
extern s32 D_00245424; /* out free clusters */
extern s32 D_00245428; /* out format flag */
extern u8  D_0024542C; /* active op id (1 = GetInfo) */

#define MC_STATE_BYTES ((u8 *)&D_00245410)

/* Starts an asynchronous sceMcGetInfo probe on (port, slot) and marks the slot descriptor busy. */
void memcard_start_get_info(s32 port, s32 slot)
{
    s32 p = port;
    s32 s = slot;
    u32 offset = (p * 5) * 4;
    u8 *slot_busy = &MC_STATE_BYTES[offset + (s * 5) * 4 + 0x878];

    if (sceMcGetInfo(p, s, &D_00245420, &D_00245424, &D_00245428) == 0) {
        D_00245410 = 1;
        D_00245414 = s;
        D_00245418 = p;
        D_0024542C = 1;
        *slot_busy = 1;
    }
}
