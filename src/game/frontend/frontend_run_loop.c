#include "ps2types.h"

extern void pad_poll_all(void);         /* func_00123090 */
extern void frontend_begin_frame(void); /* func_001D0050 */
extern void gs_swap_buffers(void);      /* func_00122760 */
extern void text_flush_queued(void);    /* func_0012B2B0 */
extern void gs_ot_kick(void);           /* func_0012BC70 */

typedef s32 (*FrontendFrameFn)(u64);

/*
 * Runs the standard frontend frame loop until `on_frame(user_arg)` returns 0:
 * polls pads, starts the frame, invokes `on_frame`, swaps buffers, flushes text, and kicks OT.
 */
void frontend_run_loop(FrontendFrameFn on_frame, u32 user_arg)
{
    while (1) {
        pad_poll_all();
        frontend_begin_frame();
        if (on_frame(user_arg) == 0) {
            break;
        }
        gs_swap_buffers();
        text_flush_queued();
        gs_ot_kick();
    }
}
