/* @orig func_001AC3C0 0x001AC3C0 */
#include "ps2types.h"

extern u8 D_001F36C1; /* +0x1fd1($gp): audio output mode (0..2) */

/**
 * audio_set_output_mode - set the audio output mode (0..2; out-of-range values clamp to 0).
 *
 * 5 callers.
 * @orig func_001AC3C0
 */
void audio_set_output_mode(u32 mode) {
    D_001F36C1 = (mode < 3) ? (u8)mode : 0;
}
