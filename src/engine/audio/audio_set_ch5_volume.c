/* @orig func_001AC620 0x001AC620 */
#include "ps2types.h"

extern u8 D_001F36CA; /* +0x1fda($gp): channel 5 volume */
extern void func_001AC3F0(s32 channel, u32 vol);

/**
 * audio_set_ch5_volume - clamp channel 5 volume to [0, 127], store it, and send it to IOP.
 *
 * 7 callers.
 * @orig func_001AC620
 */
void audio_set_ch5_volume(s32 vol) {
    if (vol < 0) {
        vol = 0;
    } else if (vol > 0x7F) {
        vol = 0x7F;
    }
    D_001F36CA = (u8)vol;
    func_001AC3F0(5, D_001F36CA);
}
