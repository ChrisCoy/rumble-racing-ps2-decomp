/* @orig func_001BB2E0 0x001BB2E0 */
#include "ps2types.h"

// Forward declarations of callees
extern void gs_ot_select_layer(s32 arg0);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void render_set_gs_bitblt(s32 arg0, u32 arg1, s32 arg2, s32 arg3, s32 t0, s32 t1, s32 t2, s32 t3, u32 sp0, u32 sp8, u32 sp10);

// Global data pointers (named by address)
extern u8 *g_scene_mgr;
extern u8 *D_001ED120;
extern u8 *g_render_state;

/*
 * func_001BB2E0:
 * Calculates UI/sprite bounding box coordinates with clipping,
 * enqueues/renders the element via func_0012E800, and updates texture/draw buffer offsets.
 */
void fx_sun_blit_zbuf_patch(void) {
    u8 *obj = *(u8 **)(g_scene_mgr + 4);
    s32 index = *(s32 *)(obj + 0x1194);
    u8 *base = *(u8 **)obj;
    u8 *ctx = D_001ED120 + (index << 8);
    u8 *elem = ctx + 0x1980;

    f32 fx = *(f32 *)(ctx + 0x1a34);
    f32 fy = *(f32 *)(ctx + 0x1a38);

    s32 s0 = (s32)fx - 4;
    s32 s1 = (s32)fy - 2;

    f32 boundW = *(f32 *)(base + 0x430);
    f32 boundH = *(f32 *)(base + 0x434);

    if ((f32)s0 < boundW && (f32)s1 < boundH && (s0 + 8) > 0 && (s1 + 5) > 0) {
        if (elem[0xc4] == 0) {
            gs_ot_select_layer(1);
            gs_ot_set_mode(2, 0.0f);

            *(s32 *)(elem + 0xa4) = 0;
            *(s32 *)(elem + 0xa8) = 0;
            *(s32 *)(elem + 0xac) = 8;
            *(s32 *)(elem + 0xb0) = 5;

            if (s0 < 0) {
                *(s32 *)(elem + 0xac) = s0 + 8;
                s0 = 0;
            }

            if (s1 < 0) {
                *(s32 *)(elem + 0xb0) = s1 + 5;
                s1 = 0;
            }

            s32 endX = s0 + 8;
            if ((f32)endX > boundW) {
                s32 maxW = (s32)boundW;
                *(s32 *)(elem + 0xac) = maxW - s0;
                *(s32 *)(elem + 0xa4) = 8 - *(s32 *)(elem + 0xac);
                s0 = maxW - 8;
            }

            s32 endY = s1 + 5;
            if ((f32)endY > boundH) {
                s32 maxH = (s32)boundH;
                *(s32 *)(elem + 0xb0) = maxH - s1;
                *(s32 *)(elem + 0xa8) = 5 - *(s32 *)(elem + 0xb0);
                s1 = maxH - 5;
            }

            s32 offsetX = (s32)(*(f32 *)(base + 0x438) * *(f32 *)(base + 0x490));
            s32 offsetY = (s32)(*(f32 *)(base + 0x43c) * *(f32 *)(base + 0x494));

            render_set_gs_bitblt(0xe00, *(u32 *)(elem + 0xa0), 0x31, 8, 5, 0x200, s0 + offsetX, s1 + offsetY, 0x40, 0x20, 0x10);
            render_flush_dirty_state();

            u8 *buf = g_render_state;
            s32 pending = *(s32 *)(buf + 0x608);
            if (pending != 0) {
                gs_ot_add_copy(*(u32 *)(buf + 0x574), *(s32 *)((u8 *)(buf) + 0x608));
                *(s32 *)(buf + 0x610) += *(s32 *)(buf + 0x608);

                s32 strideFactor = *(s32 *)(buf + 0x614);
                s32 computedOffset = strideFactor * 160000;
                *(s32 *)(buf + 0x574) = *(s32 *)(buf + 0x570) + computedOffset + (*(s32 *)(buf + 0x610) << 4);
                *(s32 *)(buf + 0x608) = 0;
            }
            return;
        }
    }

    *(s32 *)(elem + 0xac) = 0;
    *(s32 *)(elem + 0xb0) = 0;
    elem[0xc4] = 0;
}
