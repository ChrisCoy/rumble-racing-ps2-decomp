/* @orig func_001CC5E0 0x001CC5E0 */
#include "ps2types.h"

extern void gs_ot_reset_frame(void); /* func_0012C160 */
extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_layer_offset(s32); /* func_0012C1F0 */
extern void gs_ot_set_mode(s32 a0, f32 f12); /* func_0012C270 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void gs_ot_kick(void); /* func_0012C370 */
extern void RR_GsSyncPathZero(void); /* func_0012C460 */
extern void render_reset_cursor(void); /* func_0012DF20 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void prim_set_viewport(u32 a0, u32 a1, u32 a2, u32 a3); /* func_00170370 */
extern void prim_set_screen(u32 a0, u32 a1, f32 f12, f32 f13); /* func_00170580 */

void gfx_init_frame_state(void) {
    u8 *ctx;
    u8 *sec;
    s32 count;

    RR_GsSyncPathZero();
    render_reset_cursor();
    gs_ot_reset_frame();
    gs_ot_select_layer(0);
    gs_ot_set_layer_offset(0);
    gs_ot_set_mode(1, 0.0f);

    ctx = (u8 *)GP32(-0x7B50);
    sec = ctx + 0x340;

    *(u64 *)(ctx + 0x2d0) = 0xFF00000001080000ULL;
    *(u64 *)(ctx + 0x330) |= 0x400000ULL;
    *(u64 *)(sec + 0x50) = 0xFF00000001080000ULL;
    *(u64 *)(sec + 0xb0) |= 0x400000ULL;

    ctx = (u8 *)GP32(-0x7B50);
    *(u64 *)(ctx + 0x590) = 0x10ULL;

    ctx = (u8 *)GP32(-0x7B50);
    *(u8 *)(ctx + 0x5a0) &= 0xfe;

    ctx = (u8 *)GP32(-0x7B50);
    *(u64 *)(ctx + 0x600) |= 0x20000ULL;

    ctx = (u8 *)GP32(-0x7B50);
    *(u64 *)(ctx + 0x320) = ((u64)(u32)(s32)-64.0f << 32) | 0x6cULL;
    *(u64 *)(ctx + 0x330) |= 0x4000ULL;

    ctx = (u8 *)GP32(-0x7B50);
    sec = ctx + 0x340;
    *(u8 *)(ctx + 0x2a4) = (*(u8 *)(ctx + 0x2a4) & 0xfe) | 1;
    *(u64 *)(ctx + 0x330) |= 0x1000ULL;
    *(u8 *)(sec + 0x24) = (*(u8 *)(sec + 0x24) & 0xfe) | 1;
    *(u64 *)(sec + 0xb0) |= 0x1000ULL;

    ctx = (u8 *)GP32(-0x7B50);
    sec = ctx + 0x340;
    *(u64 *)(ctx + 0x2c0) = 0x3180AULL;
    *(u64 *)(ctx + 0x330) |= 0x2000000ULL;
    *(u64 *)(sec + 0x40) = 0x3180AULL;
    *(u64 *)(sec + 0xb0) |= 0x2000000ULL;

    ctx = (u8 *)GP32(-0x7B50);
    sec = ctx + 0x340;
    *(u64 *)(ctx + 0x2e0) = 0x720000007000ULL;
    *(u64 *)(ctx + 0x330) |= 0x800000ULL;
    *(u64 *)(sec + 0x60) = 0x720000007000ULL;
    *(u64 *)(sec + 0xb0) |= 0x800000ULL;

    {
        u64 packed = ((u64)(s64)(s32)0.0f) |
                     (((u64)(s64)(s32)511.0f) << 16) |
                     (((u64)(s64)(s32)0.0f) << 32) |
                     (((u64)(s64)(s32)447.0f) << 48);

        ctx = (u8 *)GP32(-0x7B50);
        sec = ctx + 0x340;
        *(u64 *)(ctx + 0x290) = packed;
        *(u64 *)(ctx + 0x330) |= 0x400ULL;
        *(u64 *)(sec + 0x10) = packed;
        *(u64 *)(sec + 0xb0) |= 0x400ULL;
    }

    render_flush_dirty_state();

    ctx = (u8 *)GP32(-0x7B50);
    count = *(s32 *)(ctx + 0x608);
    if (count != 0) {
        gs_ot_add_copy(*(u32 *)(ctx + 0x574), count);

        ctx = (u8 *)GP32(-0x7B50);
        *(s32 *)(ctx + 0x610) += *(s32 *)(ctx + 0x608);

        ctx = (u8 *)GP32(-0x7B50);
        *(u32 *)(ctx + 0x574) = *(u32 *)(ctx + 0x570) +
                                (u32)(*(s32 *)(ctx + 0x614) * 160000) +
                                (u32)(*(s32 *)(ctx + 0x610) * 16);
        ctx = (u8 *)GP32(-0x7B50);
        *(s32 *)(ctx + 0x608) = 0;
    }

    gs_ot_kick();
    RR_GsSyncPathZero();

    prim_set_screen(0x200, 0x1c0, 1.0f, 1.0f);
    prim_set_viewport(0, 0, 0x200, 0x1c0);

    {
        u8 *vec = (u8 *)GP32(-0x6640);
        *(f32 *)(vec + 0xc0) = 0.5f;
        *(f32 *)(vec + 0xc4) = 0.5f;
        *(f32 *)(vec + 0xc8) = 0.5f;
        *(f32 *)(vec + 0xcc) = 1.0f;
        *(s32 *)(vec + 0x90) = 0;
    }
}
