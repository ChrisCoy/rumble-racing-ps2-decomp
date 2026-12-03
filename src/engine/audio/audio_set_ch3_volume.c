/* @orig func_001AC570 0x001AC570 */
#include "ps2types.h"

extern void func_001AC3F0(s32 channel, u8 vol);
extern volatile u8 D_001F36C7; /* +0x1fd7($gp): channel 3 volume */

/**
 * audio_set_ch3_volume - clamp channel 3 volume to [0, 127], store it, and send it to IOP.
 *
 * 2 callers.
 * @orig func_001AC570
 */
void audio_set_ch3_volume(s32 vol) {
    if (vol < 0) {
        vol = 0;
    } else if (vol >= 0x80) {
        vol = 0x7F;
    }
    D_001F36C7 = (u8)vol;
    func_001AC3F0(3, D_001F36C7);
}
