/* @orig func_001AC050 0x001AC050 */
#include "ps2types.h"

extern void *audio_cmd_alloc(s32 opcode); /* func_001ABFB0 */

/**
 * audio_cmd_play_3d_sfx - enqueue audio command 3 (3D sound effect) with fixed-point pos and params.
 *
 * Encodes pos[0..2] as 20.12 fixed-point (* 4096.0f) and param1/param2 as 16.16 (* 65536.0f).
 * Caller: audio_play_3d_sfx.
 * @orig func_001AC050
 */
void audio_cmd_play_3d_sfx(f32 param1, f32 param2, u16 sfx_id, f32 *pos)
{
    u8 *cmd = (u8 *)audio_cmd_alloc(3);
    if (cmd != NULL) {
        *(u16 *)(cmd + 0x02) = sfx_id;
        *(s32 *)(cmd + 0x08) = (s32)(pos[0] * 4096.0f);
        *(s32 *)(cmd + 0x0C) = (s32)(pos[1] * 4096.0f);
        *(s32 *)(cmd + 0x10) = (s32)(pos[2] * 4096.0f);
        *(s32 *)(cmd + 0x14) = (s32)(param1 * 65536.0f);
        *(s32 *)(cmd + 0x18) = (s32)(param2 * 65536.0f);
        *(s32 *)(cmd + 0x04) = 1;
    }
}
