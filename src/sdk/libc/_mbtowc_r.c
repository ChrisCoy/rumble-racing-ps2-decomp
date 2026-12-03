/* @orig func_00119430 0x00119430 */
#include "ps2types.h"

/* _mbtowc_r: converts a multibyte character to a wide character (C locale). */
s32 _mbtowc_r(void *reent, volatile u32 *pwc, const u8 *s, u32 n)
{
    volatile u32 dummy;

    (void)reent;

    if (pwc == NULL) {
        pwc = &dummy;
    }
    if (s == NULL) {
        return 0;
    }
    if (n == 0) {
        return -1;
    }

    *pwc = *s;
    return (*s != 0);
}
