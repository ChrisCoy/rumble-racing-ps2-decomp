#include "ps2types.h"

typedef void (*FrontendScreenFn)(u32);

extern void frontend_subloop_init(void);             /* func_001CFFF0 */
extern void frontend_run_loop(u32 on_frame, u32 arg); /* func_001D0090 */
extern void gfx_screen_fade_loop(s32 arg0, s32 arg1); /* func_001CC950 */
extern void frontend_subloop_cleanup(void);          /* func_001D0020 */

/*
 * Runs a self-contained frontend screen: initializes gfx/font, calls `on_enter(arg)`,
 * runs `frontend_run_loop(on_frame, arg)`, clears/fades via func_001CC950(1, 1),
 * calls `on_exit(arg)`, and cleans up gfx/font.
 */
void frontend_run_screen(FrontendScreenFn on_enter, FrontendScreenFn on_exit, u32 on_frame, u32 arg)
{
    frontend_subloop_init();
    on_enter(arg);
    frontend_run_loop(on_frame, arg);
    gfx_screen_fade_loop(1, 1);
    on_exit(arg);
    frontend_subloop_cleanup();
}
