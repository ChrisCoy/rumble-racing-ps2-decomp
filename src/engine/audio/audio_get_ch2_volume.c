/* @orig func_001AC550 0x001AC550 */
#include "ps2types.h"

/**
 * audio_get_ch2_volume - return channel 2 volume from $gp+0x1FD5 (D_001F36C5).
 *
 * 6 callers.
 * @orig func_001AC550
 */
s32 audio_get_ch2_volume(void)
{
    return GP8(0x1FD5);
}
