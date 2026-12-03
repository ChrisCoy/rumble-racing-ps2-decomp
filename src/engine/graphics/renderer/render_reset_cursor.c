/* @orig func_0012DF20 0x0012DF20 */
#include "ps2types.h"

struct UnkState {
    u8 pad_000[0x570];
    u32 base_ptr;       /* 0x570 */
    u32 cur_ptr;        /* 0x574 */
    u8 pad_578[0x98];
    volatile s32 col;   /* 0x610 */
    s32 row;            /* 0x614 */
};

extern struct UnkState *D_FFFF84B0;

/* Resets the column index to 0 and updates cur_ptr from base_ptr, row, and col. */
void render_reset_cursor(void) {
    D_FFFF84B0->col = 0;
    D_FFFF84B0->cur_ptr = D_FFFF84B0->base_ptr + D_FFFF84B0->row * 160000 + D_FFFF84B0->col * 16;
}
