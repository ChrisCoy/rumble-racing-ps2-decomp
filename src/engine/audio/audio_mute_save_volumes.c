/* @orig func_001AC440 0x001AC440 */
#include "ps2types.h"

extern s32 audio_get_ch1_volume(void); /* func_001AC500 */
extern s32 audio_get_ch5_volume(void); /* func_001AC660 */
extern void audio_set_ch1_volume(s32 vol); /* func_001AC4C0 */
extern void audio_set_ch5_volume(s32 vol); /* func_001AC620 */

extern s32 D_001ECE18; /* saved ch1 volume (-1 when not muted) */
extern s32 D_001ECE1C; /* saved ch5 volume (-1 when not muted) */

/**
 * audio_mute_save_volumes - save channel 1 and channel 5 volumes and mute both to 0.
 *
 * Restored later by audio_unmute_restore_volumes. Caller: func_001B17A0.
 * @orig func_001AC440
 */
void audio_mute_save_volumes(void) {
    D_001ECE18 = audio_get_ch1_volume();
    D_001ECE1C = audio_get_ch5_volume();
    audio_set_ch1_volume(0);
    audio_set_ch5_volume(0);
}
