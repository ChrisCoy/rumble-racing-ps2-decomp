/* @orig func_0011A978 0x0011A978 */
#include "ps2types.h"

/*
 * Re-entrant sbrk wrapper (_sbrk_r).
 * Clears errno (D_0024AFE0), calls sbrk(increment), and if it fails (-1)
 * with a non-zero errno, stores errno into the reentrancy struct's _errno field.
 */

extern s32 D_0024AFE0; /* errno */

extern void *sbrk(s32 increment);

void *_sbrk_r(s32 *reent_errno, s32 increment)
{
    void *res;

    D_0024AFE0 = 0;
    res = sbrk(increment);

    if (res == (void *)-1) {
        if (D_0024AFE0 != 0) {
            *reent_errno = D_0024AFE0;
        }
    }

    return res;
}
