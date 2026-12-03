#include "ps2types.h"

typedef struct PropAudioNode {
    u8                    pad_00[0x166];
    s16                   audio_ch;  /* +0x166: active 3D audio channel (-1 if none) */
    u8                    pad_168[0x178 - 0x168];
    struct PropAudioNode *next;      /* +0x178 */
} PropAudioNode;

#define PROP_ACTIVE_LIST (*(PropAudioNode **)(ps2_gp + 0x1FF4))
#define PROP_NODE_POOL   (*(void **)(ps2_gp + 0x23FC))

extern void audio_3d_channel_stop(s32 channel); /* func_001ADAF0 */
extern void freelist_pool_destroy(void *ptr); /* func_00121720 */

/* Stops any ambient 3D audio channels owned by active props and frees the prop pool. */
void prop_pool_shutdown(void)
{
    PropAudioNode *node = PROP_ACTIVE_LIST;

    while (node != NULL) {
        if (node->audio_ch >= 0) {
            audio_3d_channel_stop(node->audio_ch);
        }
        node = node->next;
    }

    freelist_pool_destroy(PROP_NODE_POOL);
    PROP_NODE_POOL = NULL;
}
