#include "ps2types.h"

extern void strcpy(void *dst, u32 src_addr);
extern void hud_format_score_digits(void *dst, s32 val, s32 unused); /* func_001D0520 */

/* Clamps `score` to 9,999,999 and formats it right-aligned into a 7-space string buffer. */
void hud_format_score(void *dst, s32 score)
{
    if (score > 9999999) {
        score = 9999999;
    }
    strcpy(dst, 0x001E95D8); /* "       " (7 spaces) */
    hud_format_score_digits(dst, score, 0);
}
