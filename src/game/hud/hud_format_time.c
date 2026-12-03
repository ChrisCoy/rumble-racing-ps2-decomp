/* @orig func_001D1AA0 0x001D1AA0 */
#include "ps2types.h"

extern void strcpy(char *dst, s32 src);
extern void hud_format_two_digits(char *out, s32 val, s32 pad_zero);

/* Formats 1200-Hz race ticks into "mm:ss.cs" using the "00:00.00" template at 0x001E95F0. */
void hud_format_time(char *out, s32 ticks) {
    s32 total = ticks % 0x41eb00;
    s32 mins = total / 72000;
    s32 remainder = total % 72000;
    s32 secs = remainder / 1200;
    s32 rem_ticks = remainder % 1200;
    s32 centisecs = (rem_ticks * 100) / 1200;

    strcpy(out, 0x1e95f0); /* "00:00.00" */
    hud_format_two_digits(out, mins, 1);
    hud_format_two_digits(out + 3, secs, 1);
    hud_format_two_digits(out + 6, centisecs, 1);
}
