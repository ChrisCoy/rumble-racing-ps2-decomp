/* @orig func_0010A0E0 0x0010A0E0 */
#include "ps2types.h"

extern void _iEnableDmac(void);

/* Enables the DMAC and issues a memory synchronization barrier. */
void iEnableDmac(void) {
    _iEnableDmac();
    __sync_synchronize();
}
