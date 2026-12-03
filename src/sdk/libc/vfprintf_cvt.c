/* @orig func_0011C9E0 0x0011C9E0 */
#include "ps2types.h"

/*
 * cvt: converts a floating point number (or double-precision / 64-bit value)
 * to string format (like ecvt/fcvt). Handles formatting modes ('f', 'e', 'E', 'g', 'G'),
 * sign extraction, precision adjustment, and trailing zero padding.
 */

extern char *_dtoa_r(u32 param1, s64 val, s32 mode, s32 precision, s32 *decpt, s32 *pStack0, char **pStack4);
extern s64 dpsub(s32 param1, s64 val);
extern s32 dpcmp(s64 val, s32 param2);

char *vfprintf_cvt(u32 param_1, s64 val, s32 precision, u32 flags, char *sign, s32 *decpt, s32 format, s32 *length) {
    s32 mode;
    char *buf;
    char *end_ptr;
    s32 dec_val;
    s32 stack_var0;
    char *stack_ptr;

    if (format == 'f') {
        mode = 3;
    } else {
        if (format == 'e' || format == 'E') {
            precision++;
        }
        mode = 2;
    }

    if (val < 0) {
        *sign = '-';
        val = dpsub(0, val);
    } else {
        *sign = '\0';
    }

    buf = _dtoa_r(param_1, val, mode, precision, decpt, &stack_var0, &stack_ptr);

    if (format != 'g' && format != 'G' || (flags & 1) != 0) {
        end_ptr = buf + precision;
        if (format == 'f') {
            if (*buf == '0') {
                if (dpcmp(val, 0) != 0) {
                    *decpt = 1 - precision;
                }
            }
            dec_val = *decpt;
            end_ptr += dec_val;
        }

        if (dpcmp(val, 0) == 0) {
            stack_ptr = end_ptr;
        }

        while (stack_ptr < end_ptr) {
            *stack_ptr++ = '0';
        }
    }

    *length = (s32)(stack_ptr - buf);
    return buf;
}
