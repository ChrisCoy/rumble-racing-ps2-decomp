/* @orig func_00115940 0x00115940 */
#include "ps2types.h"

/* dpcmp (soft-float double compare). */
extern s32 dpcmp(u64 a, u64 b); /* func_0011F308 */

/* matherr: compares the 64-bit double at offset 8 of the exception record with
 * itself (result discarded) and always returns 0.
 * NOTE: the original passes the double as one 64-bit register in $a0 and $a1
 * (R5900 ABI). */
s32 matherr(u8 *exc)
{
    u64 arg = *(u64 *)(exc + 8);

    dpcmp(arg, arg);
    return 0;
}
