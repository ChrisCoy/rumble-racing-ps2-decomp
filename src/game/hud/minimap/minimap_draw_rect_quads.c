/* @orig func_001C9A50 0x001C9A50 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern void prim_draw(s32, void *, void *, s32, s32);

/*
 * Global context pointer located at -0x7b50($gp)
 */
extern u8 *D_001C9A50_gp; /* Placeholder for GP-relative base object pointer */

/*
 * func_001C9A50:
 * Updates rendering/display parameters and state buffers on a global context object,
 * then invokes func_0016FD80 on sub-blocks of the object passed in $a0 ($s0).
 */
void minimap_draw_rect_quads(u8 *obj)
{
    u8 *base = (u8 *)GP32(-0x7B50);

    *(u64 *)(base + 0x590) = 0x48;
    *(u8 *)(base + 0x5a0) &= ~1;
    *(u64 *)(base + 0x600) |= 0x20000;
    *(u64 *)(base + 0x280) = 0x44;
    *(u64 *)(base + 0x330) |= 0x40000;
    *(u64 *)(base + 0x340) = 0x44;
    *(u64 *)(base + 0x3f0) |= 0x40000;

    render_flush_dirty_state();

    if (*(s32 *)(base + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(base + 0x574), *(s32 *)((u8 *)(base) + 0x608));
        *(s32 *)(base + 0x610) += *(s32 *)(base + 0x608);

        /*
         * Multiplier calculation:
         * a0 = a1 * 32 - a1 = 31 * a1
         * a0 = a0 * 4 = 124 * a1
         * a1 = a0 + a1 = 125 * a1
         * a0 = a1 * 4 = 500 * a1
         * a0 = a1 + a0 = 625 * a1
         * a0 = a0 * 256 = 160000 * a1
         */
        *(s32 *)(base + 0x574) = *(s32 *)(base + 0x570) +
                                 (*(s32 *)(base + 0x614) * 160000) +
                                 (*(s32 *)(base + 0x610) << 4);

        *(s32 *)(base + 0x608) = 0;
    }

    prim_draw(3, obj + 0x1a0, obj + 0x260, 0, 0xc);
    prim_draw(3, obj + 0x20, obj + 0xe0, 0, 0xc);
}
