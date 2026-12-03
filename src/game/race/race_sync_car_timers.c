#include "ps2types.h"

extern s32 D_001F2270;            /* active car count */
extern u8 *D_001F2280[];          /* active car pointers */
extern void race_update_standings(s32 dt);

/*
 * race_sync_car_timers (@orig func_0017BA80)
 *
 * Copies each active car's lap/race timer baselines from the 24-byte-stride
 * race-results table at 0x00228640 (scaled by 12) and ticks func_00175210(0).
 */
void race_sync_car_timers(void)
{
    const u8 *tbl = (const u8 *)0x00228640;
    s32 i;

    for (i = 0; i < D_001F2270; i++) {
        u8 *car = D_001F2280[i];
        const u8 *rec = tbl + (u32)car[0x137] * 24u;
        *(s32 *)(car + 0x10c) = *(const s32 *)(rec + 8) * 12;
        *(s32 *)(D_001F2280[i] + 0x110) = *(const s32 *)(rec + 0x0c) * 12;
    }

    race_update_standings(0);
}
