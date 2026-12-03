#include "ps2types.h"
#include "engine/audio/audio_3d.h"

extern void util_mem_set(void *dest, s32 val, u32 size);                /* func_001209B0 */
extern void audio_ch_list_init(AudioChList *list);                      /* func_001ADBC0 */
extern void audio_ch_list_append(AudioChList *list, AudioChNode *node); /* func_001ADBD0 */

#define AUDIO_3D_POOL   ((AudioChNode *)(ps2_gp + 0x1B20))
#define AUDIO_3D_FREE   (*(AudioChList *)(ps2_gp + 0x1B10))
#define AUDIO_3D_ACTIVE (*(AudioChList *)(ps2_gp + 0x1B00))

/*
 * Initializes the 64-slot 3D audio channel pool ($gp+0x1B20) and its
 * active/free lists, pushing all 64 slots onto the free list.
 */
void audio_3d_pool_init(void)
{
    s32 i;
    AudioChNode *node;

    util_mem_set(AUDIO_3D_POOL, 0, AUDIO_3D_MAX_CHANNELS * sizeof(AudioChNode));
    audio_ch_list_init(&AUDIO_3D_FREE);
    audio_ch_list_init(&AUDIO_3D_ACTIVE);

    node = AUDIO_3D_POOL;
    for (i = 0; i < AUDIO_3D_MAX_CHANNELS; i++) {
        node->unk_04 = 0;
        node->id = -1;
        node->slot = (u8)i;
        node->active = 0;
        audio_ch_list_append(&AUDIO_3D_FREE, node);
        node++;
    }
}
