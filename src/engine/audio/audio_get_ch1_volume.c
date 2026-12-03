/* @orig func_001AC500 0x001AC500 */
#include "ps2types.h"

/**
 * audio_get_ch1_volume - return channel 1 volume from $gp+0x1FD3 (D_001F36C3).
 *
 * 5 callers.
 * @orig func_001AC500
 */
s32 audio_get_ch1_volume(void)
{
    return GP8(0x1FD3);
}
