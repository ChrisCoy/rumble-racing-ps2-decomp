/* @orig func_0010F928 0x0010F928 */
#include "ps2types.h"

/* Forward declarations */
extern s32 sceCdSync(s32);
extern u32 D_001DC034;

/**
 * sceCdCallback: Sets a new CD callback function and returns the previous one,
 * provided func_00111050(1) returns 0.
 *
 * Address: 0x0010F928
 */
u32 sceCdCallback(u32 newCallback) {
    u32 prevCallback = 0;

    if (sceCdSync(1) == 0) {
        prevCallback = D_001DC034;
        D_001DC034 = newCallback;
    }

    return prevCallback;
}
