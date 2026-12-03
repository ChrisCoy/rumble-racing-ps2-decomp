#ifndef READABLE_TIMER_H
#define READABLE_TIMER_H

#include "ps2types.h"

/*
 * 64-bit COP0 Count stopwatch / profiler manager (`g_timer_mgr`, D_001EAC00, $gp-0x6AF0).
 *
 * Types only: headers under include/ are not alias-mapped by
 * ps2tr/names.py, so extern declarations stay in each .c file.
 */

#define TIMER_MAX_SLOTS  5

typedef struct TimerSlot {
    s64 start_ticks;  /* +0x00 */
    s64 stop_ticks;   /* +0x08 */
    u8  running;      /* +0x10 */
    u8  pad_11[7];    /* +0x11..+0x17 */
} TimerSlot;

typedef struct TimerMgr {
    u64       base_ticks;              /* +0x00: initial COP0 Count at timer_init */
    u64       last_ticks;              /* +0x08: wrap-extended 64-bit COP0 Count */
    TimerSlot slots[TIMER_MAX_SLOTS];  /* +0x10: 5 x 0x18-byte stopwatches */
} TimerMgr;

_Static_assert(sizeof(TimerSlot) == 0x18, "TimerSlot size");
_Static_assert(__builtin_offsetof(TimerSlot, stop_ticks) == 0x08, "TimerSlot.stop_ticks");
_Static_assert(__builtin_offsetof(TimerSlot, running) == 0x10, "TimerSlot.running");
_Static_assert(__builtin_offsetof(TimerMgr, last_ticks) == 0x08, "TimerMgr.last_ticks");
_Static_assert(__builtin_offsetof(TimerMgr, slots) == 0x10, "TimerMgr.slots");

#endif /* READABLE_TIMER_H */
