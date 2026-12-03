/* @orig func_001AC2B0 0x001AC2B0 */
#include "ps2types.h"

extern void *audio_cmd_alloc(s32 opcode); /* func_001ABFB0 */
extern s32 D_001F31BC; /* +0x1acc($gp): audio enabled flag */

/**
 * audio_cmd_set_listener_pos - enqueue audio command 0x1B with 20.12 fixed-point 3D vector and flag.
 *
 * Caller: func_00181B90.
 * @orig func_001AC2B0
 */
void audio_cmd_set_listener_pos(f32 *vec, u8 flag)
{
    if (D_001F31BC != 0) {
        u8 *cmd = (u8 *)audio_cmd_alloc(0x1B);
        if (cmd != 0) {
            *(s32 *)(cmd + 0x4) = (s32)(vec[0] * 4096.0f);
            *(s32 *)(cmd + 0x8) = (s32)(vec[1] * 4096.0f);
            *(s32 *)(cmd + 0xC) = (s32)(vec[2] * 4096.0f);
            *(cmd + 0x1) = flag;
        }
    }
}
