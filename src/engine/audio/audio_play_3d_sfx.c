/* @orig func_001AC1C0 0x001AC1C0 */
#include "ps2types.h"

extern s32 D_001F31BC; /* +0x1acc($gp): audio enabled flag */
extern void audio_cmd_play_3d_sfx(f32 param1, f32 param2, u16 sfx_id, f32 *pos); /* func_001AC050 */

/**
 * audio_play_3d_sfx - play a 3D sound effect if audio is enabled.
 *
 * All four arguments ($a0, $a1, $f12, $f13) are forwarded untouched to audio_cmd_play_3d_sfx.
 * 12 callers.
 * @orig func_001AC1C0
 */
void audio_play_3d_sfx(u32 sfx_id, void *pos, f32 param1, f32 param2) {
    if (D_001F31BC != 0) {
        audio_cmd_play_3d_sfx(param1, param2, (u16)sfx_id, (f32 *)pos);
    }
}
