#include "ps2types.h"

extern void *heap_alloc(s32 size, s32 align, s32 flags); /* func_00120E60 */
extern void *D_001F1B84;                                 /* camera zone list head */

#define CAM_ZONE_NODE_SIZE 0x70

/*
 * cam_zone_alloc (@orig func_0015D670)
 *
 * Allocates a 0x70-byte replay camera zone node and prepends it to D_001F1B84.
 */
void *cam_zone_alloc(void)
{
    void **node = (void **)heap_alloc(CAM_ZONE_NODE_SIZE, 2, 0x40);
    if (D_001F1B84 != NULL) {
        *node = D_001F1B84;
    } else {
        *node = NULL;
    }
    D_001F1B84 = node;
    return node;
}
