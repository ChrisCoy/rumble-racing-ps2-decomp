/* @orig func_0011A918 0x0011A918 */
#include "ps2types.h"

/* Global variable at 0x0024afe0: lui 0x25, -0x5020($s1) -> 0x00250000 - 0x5020 = 0x0024AFE0 */
extern s32 D_0024AFE0;

extern s32 read(u32 arg0, u32 arg1, u32 arg2);

/*
 * func_0011A918:
 * Calls func_00109940 with shifted arguments (arg1, arg2, arg3) after zeroing D_0024AFE0.
 * If func_00109940 returns -1 and D_0024AFE0 is non-zero, writes D_0024AFE0 into *out_val.
 * Returns the result of func_00109940.
 */
s32 _read_r(s32 *out_val, u32 arg1, u32 arg2, u32 arg3) {
    s32 ret;

    D_0024AFE0 = 0;
    ret = read(arg1, arg2, arg3);
    if (ret == -1) {
        if (D_0024AFE0 != 0) {
            *out_val = D_0024AFE0;
        }
    }
    return ret;
}
