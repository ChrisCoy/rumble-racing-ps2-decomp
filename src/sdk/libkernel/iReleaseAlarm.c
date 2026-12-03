/* @orig func_0010A140 0x0010A140 */
#include "ps2types.h"

extern void _iReleaseAlarm(void);

/* Calls func_00109190 and executes a memory barrier (sync). */
void iReleaseAlarm(void) {
    _iReleaseAlarm();
    __sync_synchronize();
}
