#include "ps2types.h"
#include "engine/audio/audio_3d.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void audio_cmd_3d_channel(f32 vol, f32 pitch, s32 op, s32 sfx_id,
                                 const f32 *pos, s32 channel); /* func_001AD9E0 */

/* Updates position, volume, and pitch on an active 3D audio channel (op 1). */
void audio_3d_channel_update(const f32 *pos, s32 channel, f32 vol, f32 pitch)
{
    audio_cmd_3d_channel(vol, pitch, AUDIO_3D_OP_UPDATE, 0, pos, channel);
}
