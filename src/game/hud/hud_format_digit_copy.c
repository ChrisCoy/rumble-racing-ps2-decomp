/* @orig func_001D19A0 0x001D19A0 */
#include "ps2types.h"

extern void strcpy(void *dst, u32 src);
extern void hud_write_ascii_digit(void *out, s32 digit);

/* Duplicate of hud_format_digit: formats a single decimal digit using the "0" template at 0x001E95E0. */
void hud_format_digit_copy(void *out, s32 digit)
{
    strcpy(out, 0x1E95E0); /* "0" */
    hud_write_ascii_digit(out, digit);
}
