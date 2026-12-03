#include "ps2types.h"
#include "engine/core/timer.h"

extern u64 timer_get_ticks(void); /* func_00163DD0 */
extern u8 *g_timer_mgr;           /* $gp-0x6AF0 */

/* Resets stopwatch slot `index` so both start_ticks and stop_ticks equal now. */
void timer_reset(s32 index)
{
    u8 *rec = g_timer_mgr + index * sizeof(TimerSlot);
    u64 now = timer_get_ticks();

    *(u64 *)(rec + __builtin_offsetof(TimerMgr, slots) + __builtin_offsetof(TimerSlot, stop_ticks)) = now;
    *(u64 *)(rec + __builtin_offsetof(TimerMgr, slots) + __builtin_offsetof(TimerSlot, start_ticks)) = now;
}
