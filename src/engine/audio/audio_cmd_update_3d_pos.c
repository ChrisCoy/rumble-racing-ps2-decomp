/* @orig func_001AC1F0 0x001AC1F0 */
#include "ps2types.h"

extern void *audio_cmd_alloc(s32 opcode); /* func_001ABFB0 */
extern s32 D_001F31BC; /* +0x1acc($gp): audio enabled flag */

/**
 * audio_cmd_update_3d_pos - enqueue audio command 0x1A with 20.12 fixed-point 3D position and scale.
 *
 * 3 callers (func_00141500, func_001424C0, func_00149C60).
 * @orig func_001AC1F0
 */
void audio_cmd_update_3d_pos(f32 scale, u16 id, const f32 *pos) {
    if (D_001F31BC != 0) {
        u8 *cmd = (u8 *)audio_cmd_alloc(0x1A);
        if (cmd != NULL) {
            *(u16 *)(cmd + 0x02) = id;
            *(s32 *)(cmd + 0x04) = (s32)(pos[0] * 4096.0f);
            *(s32 *)(cmd + 0x08) = (s32)(pos[1] * 4096.0f);
            *(s32 *)(cmd + 0x0C) = (s32)(pos[2] * 4096.0f);
            *(s32 *)(cmd + 0x10) = ((s32)(scale * 4096.0f)) >> 8;
        }
    }
}
