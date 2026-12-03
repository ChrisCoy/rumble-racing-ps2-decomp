/* @orig func_001AC510 0x001AC510 */
#include "ps2types.h"

extern u8 D_001F36C5; /* +0x1fd5($gp): channel 2 volume */
extern void func_001AC3F0(s32 channel, u32 vol);

/**
 * audio_set_ch2_volume - clamp channel 2 volume to [0, 127], store it, and send it to IOP.
 *
 * 7 callers.
 * @orig func_001AC510
 */
void audio_set_ch2_volume(s32 vol) {
    if (vol < 0) {
        vol = 0;
    } else if (vol > 0x7F) {
        vol = 0x7F;
    }
    D_001F36C5 = (u8)vol;
    func_001AC3F0(2, (u32)D_001F36C5);
}
