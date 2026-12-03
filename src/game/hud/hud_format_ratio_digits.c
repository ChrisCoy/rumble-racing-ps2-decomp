/* @orig func_001D1A40 0x001D1A40 */
#include "ps2types.h"

extern void strcpy(void *dst, const char *src);
extern void hud_write_ascii_digit(u8 *out, s32 digit);
extern const char D_001E95E8[]; /* "0/0" */

/* Formats "cur/total" into out using the "0/0" template at D_001E95E8. */
void hud_format_ratio_digits(u8 *out, s32 total, s32 cur) {
    strcpy(out, D_001E95E8);
    hud_write_ascii_digit(out, cur);
    hud_write_ascii_digit(out + 2, total);
}
