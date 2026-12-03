/* @orig func_0010A120 0x0010A120 */
#include "ps2types.h"

extern void _iSetAlarm(u32 value);

/* Calls func_00109180 with the lower 16 bits of value and issues a memory sync barrier. */
void iSetAlarm(u32 value) {
    _iSetAlarm(value & 0xffff);
    __sync_synchronize();
}
