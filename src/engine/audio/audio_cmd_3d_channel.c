#include "ps2types.h"
#include "engine/audio/audio_3d.h"

extern void *audio_cmd_alloc(u32 cmd_id); /* func_001ABFB0 */

/*
 * Emits a 3D channel IOP audio command (cmd 0x1C):
 *   op 0 = start, op 1 = update, op 2 = stop.
 * For start/update, converts world position to 12-bit fixed point (* 4096.0f)
 * and volume/pitch to 16-bit fixed point (* 65536.0f).
 */
void audio_cmd_3d_channel(f32 vol, f32 pitch, s32 op_in, s32 sfx_id_in,
                          const f32 *pos, s32 channel)
{
    s8 op = (s8)op_in;
    s16 sfx_id = (s16)sfx_id_in;
    u8 *pkt = (u8 *)audio_cmd_alloc(0x1C);

    if (pkt != NULL) {
        *(s8 *)(pkt + 1) = op;
        *(s16 *)(pkt + 2) = sfx_id;
        *(s32 *)(pkt + 4) = channel;

        if (op < AUDIO_3D_OP_STOP) {
            *(s32 *)(pkt + 0x08) = (s32)(pos[0] * 4096.0f);
            *(s32 *)(pkt + 0x0C) = (s32)(pos[1] * 4096.0f);
            *(s32 *)(pkt + 0x10) = (s32)(pos[2] * 4096.0f);
            *(s32 *)(pkt + 0x14) = (s32)(vol * 65536.0f);
            *(s32 *)(pkt + 0x18) = (s32)(pitch * 65536.0f);
        }
    }
}
