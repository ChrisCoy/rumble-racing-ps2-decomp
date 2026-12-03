/* @orig func_001AC5C0 0x001AC5C0 */
#include "ps2types.h"

extern u8 D_001F36C8; /* +0x1fd8($gp): channel 4 volume */
extern void func_001AC3F0(s32 channel, u32 vol);

/**
 * audio_set_ch4_volume - clamp channel 4 volume to [0, 127], store it, and send it to IOP.
 *
 * 5 callers.
 * @orig func_001AC5C0
 */
void audio_set_ch4_volume(s32 vol) {
    if (vol < 0) {
        vol = 0;
    } else if (vol > 0x7F) {
        vol = 0x7F;
    }
    D_001F36C8 = (u8)vol;
    func_001AC3F0(4, D_001F36C8);
}
