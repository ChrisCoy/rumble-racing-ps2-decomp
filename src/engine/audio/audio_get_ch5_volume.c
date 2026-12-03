/* @orig func_001AC660 0x001AC660 */
#include "ps2types.h"

/**
 * audio_get_ch5_volume - return channel 5 volume from $gp+0x1FDA (D_001F36CA).
 *
 * 5 callers.
 * @orig func_001AC660
 */
s32 audio_get_ch5_volume(void)
{
    return GP8(0x1FDA);
}
