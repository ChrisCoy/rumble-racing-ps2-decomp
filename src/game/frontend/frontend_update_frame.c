/* @orig func_00183B50 0x00183B50 */
#include "ps2types.h"

/*
 * func_00183B50:
 * Subroutine that executes several initialization / update functions,
 * measures elapsed COP0 Count cycles across some of these operations,
 * computes absolute or delta cycle values, and stores them in global tracking variables.
 */

/* Callee declarations */
extern void gfx_clear_screen(f32 a0, f32 a1, f32 a2);
extern void pad_poll_all(void);
extern void frontend_dispatch_screen(void);
extern void res_dispatch_chunks(void);
extern void RR_GsSyncPathZero(void);
extern void gs_swap_buffers(void);
extern void race_sample_frame_timers(void);
extern void gs_ot_kick(void);

/* Global cycle counters / timing variables (accessed via $gp relative offsets) */
#define D_00183B50_e1c (*(u32 *)(ps2_gp - 0xE1C))
#define D_00183B50_e18 (*(u32 *)(ps2_gp - 0xE18))
#define D_00183B50_e14 (*(u32 *)(ps2_gp - 0xE14))

static inline u32 get_count(void) {
    u32 count;
    __asm__ volatile("mfc0 %0, $9" : "=r"(count));
    return count;
}

void frontend_update_frame(void) {
    u32 start_count;
    u32 end_count;
    u32 diff1;
    u32 diff2;

    gfx_clear_screen(0.0f, 0.0f, 0.0f);
    pad_poll_all();
    frontend_dispatch_screen();
    res_dispatch_chunks();

    start_count = get_count();

    RR_GsSyncPathZero();
    gs_swap_buffers();
    race_sample_frame_timers();

    end_count = get_count();

    if (start_count < end_count) {
        diff1 = end_count - start_count;
    } else {
        diff1 = ~(start_count - end_count) + 1;
    }
    D_00183B50_e1c = diff1;

    diff2 = end_count - D_00183B50_e18;
    if (diff2 == 0) {
        diff2 = ~(D_00183B50_e18 - end_count) + 1;
    }
    D_00183B50_e14 = diff2;

    D_00183B50_e18 = end_count;
    gs_ot_kick();
}
