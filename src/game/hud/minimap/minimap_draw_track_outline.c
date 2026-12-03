/* @orig func_001C92B0 0x001C92B0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void gs_ot_add_ref(u32, u32); /* func_0012C290 */

/*
 * Global references
 * DAT_001e9ba0 -> D_001E9BA0 (GP - 0x7B50)
 * DAT_001eb0b0 -> D_001EB0B0 (GP - 0x6640)
 * DAT_001ed9f0 -> D_001ED9F0 (GP - 0x3D00)
 */
extern u8* g_render_state; /* D_001E9BA0 */
extern f32* g_prim_ctx; /* D_001EB0B0 */
extern u32* D_001ED9F0;

/*
 * func_001C92B0
 *
 * Initializes state fields at D_001E9BA0 (setting flags, counters, and
 * copying or clearing a 4x4 matrix depending on D_001EB0B0), calls
 * func_0012DF70, updates buffer offsets if requested, and finishes by calling
 * func_0012C290 with arguments from D_001ED9F0.
 */
void minimap_draw_track_outline(void) {
    u8 *p = g_render_state;
    f32 *srcMat;
    u64 flags;

    *(u64 *)(p + 0x590) = 0x48;
    p[0x5a0] &= ~1;  /* bit 0 := 0 (original: (x & ~1) | (0 & 1)) */

    *(u64 *)(p + 0x600) |= 0x20000;

    *(u64 *)(p + 0x280) = 0x44;
    *(u64 *)(p + 0x330) |= 0x40000;

    *(u64 *)(p + 0x340) = 0x44;
    *(u64 *)(p + 0x3f0) |= 0x40000;

    *(u32 *)(p + 0x588) = 0;
    *(u64 *)(p + 0x600) |= 0x100;

    *(u32 *)(p + 0x58c) = 1;
    *(u64 *)(p + 0x600) |= 0x200;

    srcMat = g_prim_ctx;
    if (srcMat == NULL) {
        /* Identity matrix initialization (or standard transform setup) */
        f32 *dst = (f32 *)p;
        dst[0] = 1.0f;
        dst[1] = 0.0f;
        dst[2] = 0.0f;
        dst[3] = 0.0f;
        dst[4] = 0.0f;
        dst[5] = 1.0f;
        dst[6] = 0.0f;
        dst[7] = 0.0f;
        dst[8] = 0.0f;
        dst[9] = 0.0f;
        dst[10] = 1.0f;
        dst[11] = 0.0f;
        dst[12] = 0.0f;
        dst[13] = 0.0f;
        dst[14] = 0.0f;
        dst[15] = 1.0f;
    } else {
        /* Copy 4x4 float matrix (16 floats / 64 bytes) */
        f32 *dst = (f32 *)p;
        s32 i;
        for (i = 0; i < 16; i++) {
            dst[i] = srcMat[i];
        }
    }

    *(u64 *)(p + 0x600) |= 1;

    if (p[0x40] != 1) {
        p[0x40] = 1;
        *(u64 *)(p + 0x600) |= 1;
    }

    flags = *(u64 *)(p + 0x600) | 0x80000000ULL;
    *(u64 *)(p + 0x600) = flags;

    render_flush_dirty_state();
    p = g_render_state;  /* original reloads the global after the call */

    if (*(u32 *)(p + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(p + 0x574), *(s32 *)((u8 *)(p) + 0x608));
        *(u32 *)(p + 0x610) += *(u32 *)(p + 0x608);
        *(u32 *)(p + 0x574) = *(u32 *)(p + 0x570)
                            + *(u32 *)(p + 0x614) * 160000
                            + *(u32 *)(p + 0x610) * 16;
        *(u32 *)(p + 0x608) = 0;
    }

    gs_ot_add_ref(D_001ED9F0[1], D_001ED9F0[2]);
}
