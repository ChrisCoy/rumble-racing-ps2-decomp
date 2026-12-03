/* @orig func_001B8790 0x001B8790 */
#include "ps2types.h"

extern void mpeg_bs_buf_release_ref(void *chunk);
extern u32 mpeg_bs_ring_pop(u8 *ring);

extern volatile u32 D_1000B400; /* D4_CHCR (toIPU DMA channel control) */
extern u8 D_001DD870[];         /* player active flag */
extern u8 D_001DD858[];         /* active bitstream chunk */
extern u8 D_001DD808[];         /* bitstream ring count */
extern u8 D_001DC800[];         /* bitstream ring base */

/* Stops an active MPEG player, halts toIPU DMA, and releases all buffered bitstream chunks. */
void mpeg_player_stop(s32 player)
{
    if (D_001DD870[player] != 0) {
        D_001DD870[player] = 0;
        D_1000B400 = 0;
        if (*(u32 *)(D_001DD858 + player) != 0) {
            mpeg_bs_buf_release_ref(*(void **)(D_001DD858 + player));
            *(u32 *)(D_001DD858 + player) = 0;
        }
        while (*(u32 *)(D_001DD808 + player) != 0) {
            u32 chunk = mpeg_bs_ring_pop(&D_001DC800[player]);
            mpeg_bs_buf_release_ref((void *)chunk);
        }
    }
}
