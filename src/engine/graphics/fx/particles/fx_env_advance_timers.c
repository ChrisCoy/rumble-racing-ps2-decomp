#include "ps2types.h"

struct FxEnvMgr {
    u8 pad_0000[0x32A0];
    s32 timer_a;  /* 0x32A0 */
    s32 timer_b;  /* 0x32A4 */
};

extern struct FxEnvMgr *D_001EDB28;

/*
 * fx_env_advance_timers (@orig func_001CF0C0)
 *
 * Advances both environment FX timers by delta ticks.
 */
void fx_env_advance_timers(s32 delta)
{
    D_001EDB28->timer_a += delta;
    D_001EDB28->timer_b += delta;
}
