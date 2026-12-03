#include "ps2types.h"

/*
 * hud_write_ascii_digit (@orig func_001D6F20)
 *
 * Converts a single decimal digit (0..9) to ASCII and stores it at `*out`.
 */
void hud_write_ascii_digit(u8 *out, s32 digit)
{
    *out = (u8)(digit + '0');
}
