#include "ps2types.h"
#include "engine/audio/audio_3d.h"

extern AudioChList D_001F31F0;   /* active list ($gp+0x1B00) */
extern AudioChList D_001F3200;   /* free list   ($gp+0x1B10) */
extern AudioChNode D_001F3210[]; /* 64-slot pool ($gp+0x1B20) */

extern void audio_ch_list_remove(AudioChList *list, AudioChNode *node); /* func_001ADC10 */
extern void audio_ch_list_append(AudioChList *list, AudioChNode *node); /* func_001ADBD0 */
extern void audio_cmd_3d_channel(f32 vol, f32 pitch, s32 op, s32 sfx_id,
                                 void *pos, s32 channel);               /* func_001AD9E0 */

/*
 * Stops an active 3D audio channel by slot index, returns it from the active
 * list to the free list, and emits a STOP command (op 2).
 */
void audio_3d_channel_stop(s32 channel)
{
    AudioChNode *node = &D_001F3210[channel];
    u8 dummy_pos[16];

    if (node->active != 0) {
        node->active = 0;
        audio_ch_list_remove(&D_001F31F0, node);
        audio_ch_list_append(&D_001F3200, node);
        audio_cmd_3d_channel(0.0f, 0.0f, AUDIO_3D_OP_STOP, 0, dummy_pos, channel);
    }
}
