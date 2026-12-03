#include "ps2types.h"

/*
 * hud_format_two_digits (@orig func_001D6E90)
 *
 * Formats a two-digit integer (0..99) into `out[0..1]`. When `pad_zero` is 0
 * and `val < 10`, writes left-aligned `<digit> `; otherwise pads tens with
 * `'0'` or `' '`.
 */
void hud_format_two_digits(char *out, s32 val, s32 pad_zero)
{
    if (pad_zero == 0 && val < 10) {
        out[0] = (char)val + '0';
        out[1] = ' ';
    } else {
        s32 tens = val / 10;
        if (tens == 0 && pad_zero == 0) {
            out[0] = ' ';
        } else {
            out[0] = (char)tens + '0';
        }
        out[1] = (char)(val - tens * 10) + '0';
    }
}
