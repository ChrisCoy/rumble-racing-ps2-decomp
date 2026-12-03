/* @orig func_0010A0C0 0x0010A0C0 */
#include "ps2types.h"

extern void _iDisableIntc(void);

/* Disables interrupts and issues a memory synchronization barrier. */
void iDisableIntc(void) {
    _iDisableIntc();
    __sync_synchronize();
}
