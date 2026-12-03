/* @orig func_00123370 0x00123370 */
#include "ps2types.h"
#include "engine/platform/pad.h"

extern void pad_stop_vibration(s32 port); /* func_001233B0 */

/**
 * pad_stop_all_vibration - stop vibration motors on both controller ports (0 and 1).
 *
 * 4 callers (func_00164D80, func_00165780, func_00165C80, func_00183190).
 * @orig func_00123370
 */
void pad_stop_all_vibration(void) {
    s32 port;
    for (port = 0; port < PAD_PORT_COUNT; port++) {
        pad_stop_vibration(port);
    }
}
