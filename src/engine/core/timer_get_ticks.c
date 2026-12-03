#include "ps2types.h"
#include "engine/core/timer.h"

/*
 * Reads COP0 Count ($9), handles 32-bit wraparound in g_timer_mgr->last_ticks,
 * and returns elapsed 64-bit EE CPU cycles since timer_init().
 */
s64 timer_get_ticks(void)
{
    u32 cnt = ps2_mfc0_count();
    TimerMgr *mgr = (TimerMgr *)GP32(-0x6af0);

    if (cnt < *(u32 *)&mgr->last_ticks) {
        *((u32 *)&mgr->last_ticks + 1) += 1;
    }
    *(u32 *)&mgr->last_ticks = cnt;
    return (s64)(mgr->last_ticks - mgr->base_ticks);
}
