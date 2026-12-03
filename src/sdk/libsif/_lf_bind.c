/* @orig func_0010D9A0 0x0010D9A0 */
#include "ps2types.h"

/*
 * func_0010D9A0 (_lf_bind)
 *
 * Binds/initializes a link interface:
 * If D_001DBF88 is negative, repeatedly calls func_0010C3F0 until it succeeds
 * or returns error (< 0). If the state at offset 0x24 of D_001F9F80 is 0,
 * it delays with a busy loop before retrying. Once non-zero, it resets D_001DBF88,
 * calls func_0010C5C0, and copies 4 bytes from D_001F9D80 to D_001F9FA8.
 */

extern s32 D_001DBF88;
extern u8 D_001F9F80[];
extern u8 D_001F9D80[];

extern s32 sceSifBindRpc(void *arg0, u32 arg1, s32 arg2);
extern s32 sceSifCallRpc(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, void *arg5, s32 arg6, s32 arg7, s32);

s32 _lf_bind(void)
{
    s32 res;
    volatile s32 delay;

    if (D_001DBF88 >= 0) {
        return 0;
    }

    while (1) {
        res = sceSifBindRpc(D_001F9F80, 0x80000006, 0);
        if (res < 0) {
            return -1;
        }

        if (*(s32 *)(D_001F9F80 + 0x24) != 0) {
            D_001DBF88 = 0;
            res = sceSifCallRpc(D_001F9F80, 0xFF, 0, 0, 0, D_001F9D80, 4, 0, 0);
            if (res < 0) {
                return (s32)0xFFFEFFFF;
            }

            *(u32 *)(D_001F9F80 + 0x28) = *(u32 *)D_001F9D80;
            return 0;
        }

        for (delay = 0x100000; delay != -1; delay--) {
        }
    }
}
