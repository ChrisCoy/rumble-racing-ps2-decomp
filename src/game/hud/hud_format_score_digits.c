#include "ps2types.h"

/*
 * Formats `val` (0..9,999,999) as right-aligned ASCII digits into `dst` (7 chars),
 * leaving leading-zero positions untouched (pre-filled with spaces by hud_format_score).
 */
void hud_format_score_digits(char *dst, s32 val)
{
    s32 leading_zeros = 1;
    s32 divisor = 1000000;

    while (1) {
        s32 digit = val / divisor;
        if (!leading_zeros || digit != 0 || divisor == 1) {
            *dst = (char)(digit + '0');
            leading_zeros = 0;
        }
        dst++;
        val -= digit * divisor;
        divisor /= 10;
        if (divisor <= 0) {
            break;
        }
    }
}
