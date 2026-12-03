/* @orig func_00118850 0x00118850 */
#include "ps2types.h"

extern void *D_001dc34c;
extern void *libc_get_locale_stub(void *);

/* Calls func_00118810 with the pointer stored at D_001dc34c and returns its result. */
void *localeconv(void) {
    return libc_get_locale_stub(D_001dc34c);
}
