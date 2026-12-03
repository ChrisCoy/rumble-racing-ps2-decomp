/* @orig func_001AC5B0 0x001AC5B0 */
#include "ps2types.h"

/**
 * audio_get_ch3_volume - return channel 3 volume from $gp+0x1FD7 (D_001F36C7).
 *
 * 1 caller.
 * @orig func_001AC5B0
 */
s32 audio_get_ch3_volume(void)
{
    return GP8(0x1FD7);
}
