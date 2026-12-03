/* @orig func_001AC480 0x001AC480 */
#include "ps2types.h"

extern s32 D_001ECE18; /* saved ch1 volume (-1 when not muted) */
extern s32 D_001ECE1C; /* saved ch5 volume (-1 when not muted) */
extern void audio_set_ch1_volume(s32 vol); /* func_001AC4C0 */
extern void audio_set_ch5_volume(s32 vol); /* func_001AC620 */

/**
 * audio_unmute_restore_volumes - restore channel 1 and 5 volumes saved by audio_mute_save_volumes.
 *
 * Caller: func_00165780.
 * @orig func_001AC480
 */
void audio_unmute_restore_volumes(void) {
    if (D_001ECE18 >= 0) {
        audio_set_ch1_volume(D_001ECE18);
        audio_set_ch5_volume(D_001ECE1C);
        D_001ECE18 = -1;
        D_001ECE1C = -1;
    }
}
