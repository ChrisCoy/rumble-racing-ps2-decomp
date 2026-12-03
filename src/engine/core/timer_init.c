#include "ps2types.h"
#include "engine/core/timer.h"

extern void timer_reset(s32 index); /* func_00163EC0 */
extern u8 *g_timer_mgr;             /* $gp-0x6AF0 */

/*
 * Initializes the 64-bit COP0 Count stopwatch manager: captures base_ticks
 * from COP0 Count ($9) and clears/resets all 5 stopwatch slots.
 */
void timer_init(void)
{
    s32 i;
    u64 count;

    *(u64 *)g_timer_mgr = 0;

    asm volatile("mfc0 %0, $9" : "=r"(count));
    *(u32 *)g_timer_mgr = (u32)count;

    *(u64 *)(g_timer_mgr + __builtin_offsetof(TimerMgr, last_ticks)) = *(u64 *)g_timer_mgr;

    for (i = 0; i < TIMER_MAX_SLOTS; i++) {
        *(u8 *)(g_timer_mgr + i * sizeof(TimerSlot) + __builtin_offsetof(TimerMgr, slots) +
                __builtin_offsetof(TimerSlot, running)) = 0;
        timer_reset(i);
    }
}
