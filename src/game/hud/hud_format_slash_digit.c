/* @orig func_001D19F0 0x001D19F0 */
#include "ps2types.h"

extern void strcpy(void *dst, const char *src);
extern void hud_write_ascii_digit(u8 *out, s32 digit);

/* Formats "/N" into dst using the "/0" template at 0x001E95E4. */
void hud_format_slash_digit(u8 *dst, s32 digit)
{
    strcpy(dst, (const char *)0x001E95E4); /* "/0" */
    hud_write_ascii_digit(dst + 1, digit);
}
