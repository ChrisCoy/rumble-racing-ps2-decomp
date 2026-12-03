/* @orig func_001AC4C0 0x001AC4C0 */
#include "ps2types.h"

extern volatile u8 D_001F36C3; /* +0x1fd3($gp): channel 1 volume */
extern void func_001AC3F0(s32 channel, u8 vol);

/**
 * audio_set_ch1_volume - clamp channel 1 volume to [0, 127], store it, and send it to IOP.
 *
 * 7 callers.
 * @orig func_001AC4C0
 */
void audio_set_ch1_volume(s32 vol)
{
    if (vol < 0) {
        vol = 0;
    } else if (vol > 0x7F) {
        vol = 0x7F;
    }
    D_001F36C3 = (u8)vol;
    func_001AC3F0(1, D_001F36C3);
}
