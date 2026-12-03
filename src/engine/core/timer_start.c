#include "ps2types.h"
#include "engine/core/timer.h"

extern u8 *g_timer_mgr;            /* $gp-0x6AF0 */
extern void timer_get_ticks(void); /* func_00163DD0 */

/* Starts (or resumes) stopwatch slot `index`. */
void timer_start(s32 index)
{
    u8 *rec = g_timer_mgr + index * sizeof(TimerSlot);
    *(s64 *)(rec + __builtin_offsetof(TimerMgr, slots) + __builtin_offsetof(TimerSlot, start_ticks)) =
        *(s64 *)(rec + __builtin_offsetof(TimerMgr, slots) + __builtin_offsetof(TimerSlot, start_ticks)) -
        *(s64 *)(rec + __builtin_offsetof(TimerMgr, slots) + __builtin_offsetof(TimerSlot, stop_ticks));
    timer_get_ticks();
    *(u8 *)(rec + __builtin_offsetof(TimerMgr, slots) + __builtin_offsetof(TimerSlot, running)) = 1;
}
