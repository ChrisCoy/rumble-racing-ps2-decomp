/* @orig func_0010A0A0 0x0010A0A0 */
#include "ps2types.h"

extern void _iEnableIntc(void);

/* Calls func_00109140 and issues a hardware sync barrier. */
void iEnableIntc(void) {
    _iEnableIntc();
    __sync_synchronize();
}
