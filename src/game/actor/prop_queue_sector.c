#include "ps2types.h"

extern void scene_queue_object(void *render_obj, s32 lod_level); /* func_0016BA20 */

#define PROP_SECTOR_TABLE ((void **)(ps2_gp + 0x1FFC))

/* Queues every track prop in `sector_index` onto the active SceneView draw list. */
void prop_queue_sector(s32 sector_index)
{
    u8 *node;

    for (node = (u8 *)PROP_SECTOR_TABLE[sector_index]; node != NULL; node = *(u8 **)(node + 0x174)) {
        scene_queue_object(node + 0xA0, -1);
    }
}
