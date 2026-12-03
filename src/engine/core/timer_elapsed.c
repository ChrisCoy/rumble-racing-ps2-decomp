#include "ps2types.h"
#include "engine/core/timer.h"

extern s64 timer_get_ticks(void); /* func_00163DD0 */
extern u8 *g_timer_mgr;           /* $gp-0x6AF0 */

/* Returns elapsed EE CPU ticks on stopwatch slot `index`. */
s64 timer_elapsed(s32 index)
{
    u8 *rec = g_timer_mgr + index * sizeof(TimerSlot);
    TimerSlot *slot = (TimerSlot *)(rec + __builtin_offsetof(TimerMgr, slots));
    s64 end_ticks;

    if (rec[__builtin_offsetof(TimerMgr, slots) + __builtin_offsetof(TimerSlot, running)] == 0) {
        end_ticks = slot->stop_ticks;
    } else {
        end_ticks = timer_get_ticks();
    }
    return end_ticks - slot->start_ticks;
}
