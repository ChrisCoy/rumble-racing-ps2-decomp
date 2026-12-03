/* @orig func_0017B4E0 0x0017B4E0 */
#include "ps2types.h"

/* The game's $gp (0x001F16F0). Binding it here makes GCC address these globals $gp-relative like the original,
 * so the function touches no register at all: its callers run a chain of argument-less calls
 * (00165260: ... 001B6990, 0017B4E0, 0017E160, ...) and the original leaves every register as it found it. */
#ifdef PS2_FULL_BUILD
register u8 *game_gp __asm__("$28");   /* C code never changes $gp, so it still holds 0x001F16F0 */
#else
#define game_gp ((u8 *)(u32)ps2_gp_r)
#endif

/**
 * Clears the five race per-car bookkeeping globals (0x001F22A0, 0x001F21D0,
 * 0x001F22A4, 0x001F2868, 0x001F2740) via `$gp` without clobbering any GPRs.
 *
 * @orig func_0017B4E0
 */
void race_clear_globals(void)
{
    *(u32 *)(game_gp + 0xBB0) = 0;    /* 0x001F22A0 */
    *(u32 *)(game_gp + 0xAE0) = 0;    /* 0x001F21D0 */
    *(u32 *)(game_gp + 0xBB4) = 0;    /* 0x001F22A4 */
    *(u32 *)(game_gp + 0x1178) = 0;   /* 0x001F2868 */
    *(u32 *)(game_gp + 0x1050) = 0;   /* 0x001F2740 */
}
