#include "ps2types.h"

extern void util_mem_set(void *dst, s32 val, s32 size);         /* func_001209B0 */
extern s32 freelist_pool_create(s32 count, s32 max_count, s32 align); /* func_00121670 */

#define PROP_LIST_0       (GP32(0x1FF0))
#define PROP_ACTIVE_LIST  (GP32(0x1FF4))
#define PROP_BOUNDS_LIST  (GP32(0x1FF8))
#define PROP_SECTOR_TABLE ((u8 *)(ps2_gp + 0x1FFC))
#define PROP_NODE_POOL    (*(s32 *)(ps2_gp + 0x23FC))

/*
 * Initializes the track prop/scenery lists, clears the 256-sector bucket
 * table ($gp+0x1FFC, 0x400 bytes), and allocates the 400-node prop pool.
 */
void prop_pool_init(void)
{
    PROP_LIST_0 = 0;
    PROP_ACTIVE_LIST = 0;
    PROP_BOUNDS_LIST = 0;
    util_mem_set(PROP_SECTOR_TABLE, 0, 0x400);
    PROP_NODE_POOL = freelist_pool_create(400, 400, 2);
}
