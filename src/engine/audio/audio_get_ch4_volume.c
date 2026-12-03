/* @orig func_001AC600 0x001AC600 */
#include "ps2types.h"

/**
 * audio_get_ch4_volume - return channel 4 volume from $gp+0x1FD8 (D_001F36C8).
 *
 * 4 callers.
 * @orig func_001AC600
 */
s32 audio_get_ch4_volume(void)
{
    return GP8(0x1FD8);
}
