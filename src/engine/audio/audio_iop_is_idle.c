/* @orig func_001B67F0 0x001B67F0 */
#include "ps2types.h"

extern s32 D_001F4010; /* active audio IOP transfer count */

/* Returns 1 if no audio IOP transfers are currently queued or in flight. */
s32 audio_iop_is_idle(void) {
    return D_001F4010 == 0;
}
