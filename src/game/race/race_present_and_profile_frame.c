/* @orig func_00166D00 0x00166D00 */
#include "ps2types.h"

/* Forward declaration / target definition */
void race_present_and_profile_frame(void);

/* Callees */
extern void text_set_clip_rect(u32 a0, u32 a1, u32 a2, u32 a3);
extern s32 gs_get_default_frame_step(void);
extern void gs_swap_buffers(void);
extern void text_flush_queued(void);
extern void gs_ot_select_layer(s32 a0);
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_set_mode(s32 a0, f32 f12);
extern void gs_ot_add_copy(u32, s32);
extern void gs_ot_kick(void);
extern void RR_GsSyncPathZero(void);
extern void render_flush_dirty_state(void);
extern void race_sample_frame_timers(void);
extern void prim_set_viewport(u32 a0, u32 a1, u32 a2, u32 a3);
extern void env_rt_update_all(void);
extern void perf_frame_begin(void);
extern void perf_frame_end(void);

/* Globals accessed via $gp */
extern u8 *g_render_state;       /* -0x7b50($gp): pointer to state struct */
extern u32 D_001F08D4;       /* -0xe1c($gp): elapsed count */
extern u32 D_001F08D8;       /* -0xe18($gp): last count */
extern u32 D_001F08DC;       /* -0xe14($gp): count delta */
extern u32 D_001F08C8;       /* -0xe28($gp): cycle / tick count */
extern f32 D_001F08CC;       /* -0xe24($gp): smoothing factor */

/**
 * func_00166D00 - Main loop / frame update step
 *
 * Sets up screen / render parameters, updates audio/state buffers if pending,
 * profiles execution time via COP0 Count register ($9), and computes an adaptive
 * frame / smoothing factor based on elapsed cycles.
 */
void race_present_and_profile_frame(void) {
    u32 start_count;
    u32 end_count;
    u32 delta;
    u8 *state;
    f32 f_cycles;
    f32 f_ratio;
    f32 f_target;
    f32 curr;
    u64 packed_rect;
    s32 x0, y0, x1, y1;

    gs_ot_set_layer_offset(0);
    gs_ot_select_layer(gs_get_default_frame_step() - 1);
    gs_ot_set_mode(2, 0.0f);

    text_set_clip_rect(0, 0, 0x200, 0x1c0);
    prim_set_viewport(0, 0, 0x200, 0x1c0);

    /* Construct packed 64-bit coordinate/rect: (0, 511, 0, 223) -> 0x00df000001ff0000 */
    x0 = (s32)0.0f;
    x1 = (s32)511.0f;
    y0 = (s32)0.0f;
    y1 = (s32)223.0f;
    packed_rect = ((u64)(u16)x0) |
                  (((u64)(u16)x1) << 16) |
                  (((u64)(u16)y0) << 32) |
                  (((u64)(u16)y1) << 48);

    state = g_render_state;
    *(u64 *)(state + 0x290) = packed_rect;
    *(u64 *)(state + 0x330) |= 0x400;
    *(u64 *)(state + 0x350) = packed_rect;
    *(u64 *)(state + 0x3f0) |= 0x400;

    render_flush_dirty_state();

    state = g_render_state;
    if (*(s32 *)(state + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(state + 0x574), *(s32 *)((u8 *)(state) + 0x608));
        state = g_render_state;
        *(s32 *)(state + 0x610) += *(s32 *)(state + 0x608);
        /* offset calculation: 160000 = (sll 5 - 1)<<2 + 1)<<2 + 1)<<8 */
        *(s32 *)(state + 0x574) = *(s32 *)(state + 0x570) +
                                  *(s32 *)(state + 0x614) * 160000 +
                                  (*(s32 *)(state + 0x610) << 4);
        *(s32 *)(state + 0x608) = 0;
    }

    text_flush_queued();
    perf_frame_end();

    /* Read COP0 Count register ($9) */
    __asm__ volatile("mfc0 %0, $9" : "=r"(start_count));

    RR_GsSyncPathZero();
    gs_swap_buffers();
    perf_frame_begin();
    race_sample_frame_timers();

    __asm__ volatile("mfc0 %0, $9" : "=r"(end_count));

    if (start_count < end_count) {
        D_001F08D4 = end_count - start_count;
    } else {
        D_001F08D4 = -(start_count - end_count);
    }

    delta = end_count - D_001F08D8;
    if (delta == 0) {
        delta = -(D_001F08D8 - end_count);
    }
    D_001F08DC = delta;
    D_001F08D8 = end_count;

    /* Cycle conversion and smoothing factor adjustment */
    f_cycles = (f32)D_001F08C8;
    if (f_cycles <= 4428108.0f) {
        f_ratio = 0.0f;
    } else {
        f_ratio = (f_cycles - 4428108.0f) / 393610.0f;
    }

    f_target = f_ratio * f_ratio;
    if (f_target > 1.25f) {
        f_target = 1.25f;
    }

    curr = D_001F08CC;
    if (curr < f_target) {
        D_001F08CC = curr + (f_target - curr) * 0.5f;
    } else {
        f32 step = (curr - f_target) * 0.01f;
        if (step < 0.002f) {
            step = 0.002f;
        }
        if (curr < step) {
            D_001F08CC = 0.0f;
        } else {
            D_001F08CC = curr - step;
        }
    }

    env_rt_update_all();
    gs_ot_kick();
}
