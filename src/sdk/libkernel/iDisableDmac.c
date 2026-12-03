/* @orig func_0010A100 0x0010A100 */
#include "ps2types.h"

extern void _iDisableDmac(void);

/* Disables DMAC and issues a memory synchronization barrier. */
void iDisableDmac(void) {
    _iDisableDmac();
    __sync_synchronize();
}
