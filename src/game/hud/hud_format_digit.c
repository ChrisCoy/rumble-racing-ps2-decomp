/* @orig func_001D1950 0x001D1950 */
#include "ps2types.h"

extern void strcpy(void *dst, const char *src);
extern void hud_write_ascii_digit(u8 *out, s32 digit);

/* Formats a single decimal digit into out using the "0" template at 0x001E95E0. */
void hud_format_digit(u8 *out, s32 digit)
{
    strcpy(out, (const char *)0x001E95E0); /* "0" */
    hud_write_ascii_digit(out, digit);
}
