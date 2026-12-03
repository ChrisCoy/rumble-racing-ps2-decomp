#include "ps2types.h"

extern void *heap_alloc(u32 size, u32 count, u32 align); /* func_00120E60 */

/* Ribbon trail manager descriptor (-0x3E08($gp)): [0]=pool, [1]=cur_idx, [2]=cur_buf, [3]=count */
extern u8 **D_001ED8E8;

#define FX_RIBBON_POOL_SIZE   0xAFCA0
#define FX_RIBBON_BUF_STRIDE  0x57E50
#define FX_RIBBON_FRAME_OFS   0x57E44
#define FX_RIBBON_RESET_OFS   0x57E48

/*
 * fx_ribbon_sys_init (@orig func_001BE3A0)
 *
 * Allocates the double-buffered ribbon trail pool (2 x 0x57E50 bytes) and
 * resets both buffers' frame counters and cut/reset flags.
 */
void fx_ribbon_sys_init(void)
{
    u8 *pool;
    s32 i;
    u32 offset;

    pool = (u8 *)heap_alloc(FX_RIBBON_POOL_SIZE, 2, 0x10);
    D_001ED8E8[0] = pool;
    D_001ED8E8[3] = NULL;
    D_001ED8E8[1] = NULL;
    D_001ED8E8[2] = D_001ED8E8[0];

    offset = 0;
    for (i = 0; i < 2; i++) {
        u8 *buf = D_001ED8E8[0] + offset;
        *(u32 *)(buf + FX_RIBBON_FRAME_OFS) = 0;
        *(u8 *)(buf + FX_RIBBON_RESET_OFS) = 0;
        offset += FX_RIBBON_BUF_STRIDE;
    }
}
