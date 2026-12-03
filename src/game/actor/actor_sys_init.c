/* @orig func_0016BC70 0x0016BC70 */
#include "ps2types.h"

extern u32 freelist_pool_create(u32 count, u32 elem_size, u32 align_mode);
extern u32 D_00000D70; /* actor pool A (0x190-byte blocks) */
extern u32 D_00000D6C; /* actor pool B (0x210-byte blocks) */
extern u32 D_00000F08; /* actor list head */
extern u32 D_00000F04; /* actor list tail */
extern u32 D_00000F00; /* next actor ID counter */
extern u32 D_00000AE4; /* resource relocation base */
extern u32 D_00000D74; /* overflow message bitmask */

/* Allocates the two actor object pools and resets all global actor manager state. */
void actor_sys_init(void)
{
    D_00000D70 = freelist_pool_create(0x100, 0x190, 2);
    D_00000D6C = freelist_pool_create(0x100, 0x210, 2);
    D_00000F08 = 0;
    D_00000F04 = 0;
    D_00000F00 = 0;
    D_00000AE4 = 0;
    D_00000D74 = 0;
}
