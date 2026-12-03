/* @orig func_001BEB40 0x001BEB40 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);

/*
 * Global pointer resolved at link time.
 * -0x7b50($gp) points to a global struct/state pointer.
 */
extern u8 *D_001BEB40_gp; /* Placeholder/symbol for -0x7b50($gp) */
extern void *D_FFFF84B0;

/*
 * func_001BEB40
 *
 * Updates flags/state fields in the global structure, calls func_0012DF70,
 * and if field 0x608 is non-zero, passes field 0x574 to func_0012C340,
 * accumulates 0x608 into 0x610, recalculates 0x574 with a stride formula,
 * and resets 0x608 to zero.
 */
void fx_ribbon_flush_render_state(void)
{
    u8 *state = *(u8 **)&D_FFFF84B0;

    *(u8 *)(state + 0x2a4) &= ~1;
    *(u64 *)(state + 0x330) |= 0x1000;
    *(u8 *)(state + 0x364) &= ~1;
    *(u64 *)(state + 0x3f0) |= 0x1000;

    render_flush_dirty_state();

    state = *(u8 **)&D_FFFF84B0;
    s32 count = *(s32 *)(state + 0x608);
    if (count != 0) {
        gs_ot_add_copy(*(u32 *)(state + 0x574), *(s32 *)((u8 *)(state) + 0x608));

        state = *(u8 **)&D_FFFF84B0;
        *(s32 *)(state + 0x610) += *(s32 *)(state + 0x608);

        state = *(u8 **)&D_FFFF84B0;
        s32 idx = *(s32 *)(state + 0x614);
        s32 offset = *(s32 *)(state + 0x610);
        s32 base = *(s32 *)(state + 0x570);

        /*
         * Multiplication by 160000 (0x27100):
         * a1 = (idx << 5) - idx = 31 * idx
         * a1 = (a1 << 2) + idx = 125 * idx
         * a1 = a2 + (a2 << 2) = 5 * 125 * idx = 625 * idx
         * a1 = a1 << 8 = 160000 * idx
         */
        *(s32 *)(state + 0x574) = base + (idx * 160000) + (offset << 4);

        state = *(u8 **)&D_FFFF84B0;
        *(s32 *)(state + 0x608) = 0;
    }
}
