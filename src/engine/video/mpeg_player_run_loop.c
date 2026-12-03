/* @orig func_001B9090 0x001B9090 */
#include "ps2types.h"

extern void gs_wait_vsync(void); /* func_00122810 */
extern void gs_ot_reset_frame(void); /* func_0012C160 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void gs_ot_kick(void); /* func_0012C370 */
extern void RR_GsSyncPathZero(void); /* func_0012C460 */
extern void render_reset_cursor(void); /* func_0012DF20 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern u64 timer_elapsed(s32 a0); /* func_00163E60 */
extern void prim_reset_buffer(void); /* func_0016FD40 */
extern void prim_draw(s32 a0, void *a1, s32 a2, void *a3, s32 a4); /* func_0016FD80 */
extern s32 mpeg_bs_ring_count(s32 offset); /* func_001B7B70 */
extern void mpeg_play_movie(s32 a0); /* func_001B7FE0 */
extern void mpeg_player_stop(s32 a0); /* func_001B8790 */
extern void mpeg_player_reset_stream(s32 a0); /* func_001B8840 */
extern void mpeg_player_update_all(void); /* func_001B88E0 */
extern void mpeg_gs_init_display(void); /* func_001B8AE0 */
extern void mpeg_gs_reset_display(void); /* func_001B8B40 */
extern void mpeg_render_begin(void); /* func_001B8B80 */
extern void mpeg_render_end(void); /* func_001B8EA0 */

extern u8 D_001DD871[];
extern s32 D_001DD874[];
extern s32 D_001DD878[];
extern s32 D_001DD87C[];
extern s32 D_001DD880[];
extern s32 D_001DD884[];
extern s32 D_001DD888[];
extern s32 D_001DD88C[];
extern f32 D_001DD890[];
extern f32 D_001DD894[];
extern s32 D_001DD8A4[];

/* Plays video/animation frames in a loop until completion or callback interrupt. */
void mpeg_player_run_loop(s32 a0, s32 (*cb)(s32, s32), s32 a2) {
    f32 sp70[8] __attribute__((aligned(16)));
    f32 sp90[8] __attribute__((aligned(16)));
    s32 first = 1;
    s32 prev_frame = -1;
    u64 last_time;

    mpeg_gs_init_display();
    mpeg_render_begin();
    mpeg_player_reset_stream(a0);
    last_time = timer_elapsed(0);

    while (1) {
        s32 cur_frame;
        u32 base;

        mpeg_bs_ring_count(a0);
        mpeg_player_update_all();
        if (cb != 0 && cb(a0, a2) != 0) {
            break;
        }
        if (D_001DD871[a0] != 0) {
            break;
        }
        cur_frame = *(s32 *)((u8 *)D_001DD8A4 + a0);
        if (prev_frame == cur_frame) {
            continue;
        }
        prev_frame = cur_frame;

        render_reset_cursor();
        gs_ot_reset_frame();
        prim_reset_buffer();

        if (first) {
            s32 w = *(s32 *)((u8 *)D_001DD888 + a0);
            s32 h = *(s32 *)((u8 *)D_001DD88C + a0);
            f32 fw = (f32)w / 512.0f;
            f32 fh = (f32)h / 448.0f;
            f32 x0, y0;
            u64 tex;

            base = GP32(-0x7b50);
            tex = ((u64)(s64)*(s32 *)((u8 *)D_001DD884 + a0) << 30) |
                  ((u64)(s64)*(s32 *)((u8 *)D_001DD880 + a0) << 26) |
                  ((u64)(s64)*(s32 *)((u8 *)D_001DD878 + a0) << 20) |
                  ((u64)(s64)*(s32 *)((u8 *)D_001DD87C + a0) << 14) |
                  (u64)(s64)*(s32 *)((u8 *)D_001DD874 + a0) |
                  0x8000000400000000ULL;

            *(u64 *)(base + 0x310) = tex;
            *(u64 *)(base + 0x2f0) = 5;
            *(u32 *)(base + 0x338) = 3;
            *(u64 *)(base + 0x330) |= 0x10000;
            *(u64 *)(base + 0x3d0) = tex;
            *(u64 *)(base + 0x3b0) = 5;
            *(u32 *)(base + 0x3f8) = 3;
            *(u64 *)(base + 0x3f0) |= 0x10000;

            x0 = 0.5f * (1.0f - fw);
            y0 = 0.5f * (1.0f - fh);
            sp70[0] = x0;
            sp70[1] = y0;
            sp70[2] = 1.0f;
            sp70[3] = 1.0f;
            sp70[4] = x0 + fw;
            sp70[5] = y0 + fh;
            sp70[6] = 1.0f;
            sp70[7] = 1.0f;

            sp90[0] = 0.0f;
            sp90[1] = 0.0f;
            sp90[2] = 0.0f;
            sp90[3] = 1.0f;
            sp90[4] = *(f32 *)((u8 *)D_001DD890 + a0);
            first = 0;
            sp90[5] = *(f32 *)((u8 *)D_001DD894 + a0);
            sp90[6] = 0.0f;
            sp90[7] = 1.0f;
        }

        render_flush_dirty_state();
        base = GP32(-0x7b50);
        if (*(s32 *)(base + 0x608) != 0) {
            gs_ot_add_copy(*(u32 *)(base + 0x574), *(s32 *)((u8 *)(base) + 0x608));
            base = GP32(-0x7b50);
            *(s32 *)(base + 0x610) += *(s32 *)(base + 0x608);
            base = GP32(-0x7b50);
            *(s32 *)(base + 0x574) = *(s32 *)(base + 0x570) + *(s32 *)(base + 0x614) * 160000 + (*(s32 *)(base + 0x610) << 4);
            *(s32 *)(GP32(-0x7b50) + 0x608) = 0;
        }

        prim_draw(6, sp70, 0, sp90, 2);
        while ((f32)(s32)(timer_elapsed(0) - last_time) * 3.390842e-09f < 0.030303031f) {
        }
        gs_wait_vsync();
        last_time = timer_elapsed(0);
        gs_ot_kick();
        RR_GsSyncPathZero();
    }

    mpeg_player_stop(a0);
    mpeg_play_movie(6);
    mpeg_render_end();
    mpeg_gs_reset_display();
}
