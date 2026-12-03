#include "ps2types.h"

extern s32 D_001F31BC; /* audio enabled flag ($gp+0x1ACC) */
extern void audio_cmd_play_2d_sfx(s32 sfx_id, s32 channel, s32 param); /* func_001AC130 */

/* Plays a 2D sound effect if audio is enabled (delegates to audio_cmd_play_2d_sfx). */
void audio_play_2d_sfx(s32 sfx_id, s32 channel)
{
    if (D_001F31BC != 0) {
        audio_cmd_play_2d_sfx(sfx_id, channel, -1);
    }
}
