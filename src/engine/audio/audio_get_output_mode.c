/* @orig func_001AC3E0 0x001AC3E0 */
#include "ps2types.h"

/**
 * audio_get_output_mode - return the current audio output mode from $gp+0x1FD1 (D_001F36C1).
 *
 * 4 callers.
 * @orig func_001AC3E0
 */
s32 audio_get_output_mode(void)
{
    return GP8(0x1FD1);
}
