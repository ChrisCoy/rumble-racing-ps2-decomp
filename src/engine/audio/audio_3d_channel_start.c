#include "ps2types.h"
#include "engine/audio/audio_3d.h"

extern void audio_ch_list_append(AudioChList *list, AudioChNode *node); /* func_001ADBD0 */
extern void audio_ch_list_remove(AudioChList *list, AudioChNode *node); /* func_001ADC10 */
extern void audio_cmd_3d_channel(f32 vol, f32 pitch, s8 op, s16 sfx_id,
                                 const f32 *pos, s32 channel);          /* func_001AD9E0 */

extern AudioChList D_001F31F0; /* active list ($gp+0x1B00) */
extern AudioChList D_001F3200; /* free list   ($gp+0x1B10) */
extern void *D_001F3208;       /* free list count ($gp+0x1B18) */

/*
 * Allocates a free 3D audio channel, moves it to the active list, emits a
 * START command (op 0), and returns its slot index (0..63), or -1 on failure.
 */
s32 audio_3d_channel_start(s32 sfx_id, const f32 *pos, f32 vol, f32 pitch)
{
    AudioChNode *node;

    if ((s16)sfx_id < -1) {
        return -1;
    }

    node = D_001F3200.head;
    if (D_001F3208 == NULL) {
        return -1;
    }

    audio_ch_list_remove(&D_001F3200, node);
    audio_ch_list_append(&D_001F31F0, node);
    audio_cmd_3d_channel(vol, pitch, AUDIO_3D_OP_START, (s16)sfx_id, pos, node->slot);
    node->active = 1;

    return node->slot;
}
