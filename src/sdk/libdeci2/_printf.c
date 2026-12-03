/* @orig func_0010AFA0 0x0010AFA0 */
#include "ps2types.h"

// Forward declaration of external functions and globals
extern void printfloat(u64 val); /* func_0010AE38 */
extern s64 __divdi3(s64 a, s64 b); /* func_0011CDE0 */
extern s64 __moddi3(s64 a, s64 b); /* func_0011D738 */
extern u64 __udivdi3(u64, s32); /* func_0011DE00 */
extern s32 __umoddi3(u64, s32); /* func_0011E3D0 */
extern u64 fptodp(f32 val); /* fptodp: returns the double bit pattern in $v0 */
extern void (*D_001DBF70)(s32);

/*
 * func_0010AFA0: Formatted output routine (_printf).
 * Parses a format string and arguments from an argument buffer,
 * outputting characters via the callback pointer at D_001DBF70.
 */
void _printf(const char *fmt, u64 *ap) {
    char buf[32];

    while (*fmt != '\0') {
        char *pad_ptr = (char *)0;
        s32 length_mod = 0;

        if (*fmt != '%') {
            fmt++;
            D_001DBF70((u8)*(fmt - 1));
            continue;
        }

        while (1) {
            fmt++;
            u8 ch = (u8)*fmt;
            s32 switch_val = (s32)(s8)(ch - '0');

            if ((u32)switch_val >= 0x49) {
                fmt++;
                break;
            }

            switch (switch_val) {
                case 0: { // '0' flag & field width
                    s32 width = (s32)(fmt[1] - '0');
                    if ((u32)(u8)width < 10) {
                        s32 next_digit = (s32)(fmt[2] - '0');
                        if ((u32)next_digit < 10) {
                            fmt += 2;
                            width = width * 10 + next_digit;
                            if (width > 31) {
                                width = 31;
                            }
                        } else {
                            fmt += 1;
                        }

                        pad_ptr = &buf[31 - width];
                        for (s32 i = width; i > 0; i--) {
                            buf[31 - i] = '0';
                        }
                    }
                    continue;
                }

                case 'h' - '0': // 0x38: 'h' length modifier
                    length_mod = 'h';
                    continue;

                case 'l' - '0': // 0x3C: 'l' length modifier
                    length_mod = 'l';
                    continue;

                case 'c' - '0': { // 0x33: 'c'
                    fmt++;
                    D_001DBF70((s8)*(char *)ap);
                    ap++;
                    goto next_char;
                }

                case 'o' - '0': { // 0x3F: 'o'
                    u64 val;
                    if (length_mod == 'l') {
                        val = *ap;
                    } else if (length_mod == 'h') {
                        val = *(u16 *)ap;
                    } else {
                        val = *(u32 *)ap;
                    }
                    ap++;

                    char *p = &buf[31];
                    buf[31] = '\0';
                    if (val == 0) {
                        p = &buf[30];
                        buf[30] = '0';
                    } else {
                        fmt++;
                        do {
                            *(--p) = (char)((val & 7) + '0');
                            val >>= 3;
                        } while (val != 0);
                        fmt--;
                    }
                    fmt++;

                    if (pad_ptr != (char *)0 && pad_ptr < p) {
                        p = pad_ptr;
                    }

                    while (*p != '\0') {
                        D_001DBF70((u8)*p);
                        p++;
                    }
                    goto next_char;
                }

                case 'x' - '0': { // 0x48: 'x'
                    u64 val;
                    if (length_mod == 'l') {
                        val = *ap;
                    } else if (length_mod == 'h') {
                        val = *(u16 *)ap;
                    } else {
                        val = *(u32 *)ap;
                    }
                    ap++;

                    char *p = &buf[31];
                    buf[31] = '\0';
                    if (val == 0) {
                        p = &buf[30];
                        buf[30] = '0';
                    } else {
                        fmt++;
                        do {
                            u32 digit = val & 0xF;
                            *(--p) = (char)(digit < 10 ? digit + '0' : digit + 'W');
                            val >>= 4;
                        } while (val != 0);
                        fmt--;
                    }
                    fmt++;

                    if (pad_ptr != (char *)0 && pad_ptr < p) {
                        p = pad_ptr;
                    }

                    while (*p != '\0') {
                        D_001DBF70((u8)*p);
                        p++;
                    }
                    goto next_char;
                }

                case 'd' - '0': { // 0x34: 'd'
                    s64 val;
                    if (length_mod == 'l') {
                        val = *(s64 *)ap;
                    } else if (length_mod == 'h') {
                        val = *(s16 *)ap;
                    } else {
                        val = *(s32 *)ap;
                    }
                    ap++;

                    char *p = &buf[31];
                    buf[31] = '\0';
                    if (val == 0) {
                        p = &buf[30];
                        buf[30] = '0';
                        fmt++;
                    } else {
                        if (val < 0) {
                            val = -val;
                            D_001DBF70('-');
                        }
                        fmt++;
                        if (val != 0) {
                            do {
                                s32 rem = (s32)__moddi3(val, 10);
                                *(--p) = (char)(rem + '0');
                                val = __divdi3(val, 10);
                            } while (val != 0);
                        }
                    }

                    if (pad_ptr != (char *)0 && pad_ptr < p) {
                        p = pad_ptr;
                    }

                    while (*p != '\0') {
                        D_001DBF70((u8)*p);
                        p++;
                    }
                    goto next_char;
                }

                case 'u' - '0': { // 0x45: 'u'
                    u64 val;
                    if (length_mod == 'l') {
                        val = *ap;
                    } else if (length_mod == 'h') {
                        val = *(u16 *)ap;
                    } else {
                        val = *(u32 *)ap;
                    }
                    ap++;

                    char *p = &buf[31];
                    buf[31] = '\0';
                    if (val == 0) {
                        p = &buf[30];
                        buf[30] = '0';
                    } else {
                        fmt++;
                        do {
                            s32 rem = __umoddi3(val, 10);
                            *(--p) = (char)(rem + '0');
                            val = __udivdi3(val, 10);
                        } while (val != 0);
                        fmt--;
                    }
                    fmt++;

                    if (pad_ptr != (char *)0 && pad_ptr < p) {
                        p = pad_ptr;
                    }

                    while (*p != '\0') {
                        D_001DBF70((u8)*p);
                        p++;
                    }
                    goto next_char;
                }

                case 'e' - '0': // 0x35: 'e'
                case 'f' - '0': { // 0x36: 'f'
                    f32 fval = *(f32 *)ap;
                    ap++;
                    if (fval == 0.0f) {
                        fmt++;
                        D_001DBF70('0');
                    } else {
                        fmt++;
                        u64 res = fptodp(fval);
                        printfloat(res);
                    }
                    goto next_char;
                }

                case 's' - '0': { // 0x43: 's'
                    const char *str = *(const char **)ap;
                    ap++;
                    if (*str == '\0') {
                        fmt++;
                        D_001DBF70('(');
                        D_001DBF70('n');
                        D_001DBF70('u');
                        D_001DBF70('l');
                        D_001DBF70('l');
                        D_001DBF70(')');
                    } else {
                        fmt++;
                        while (*str != '\0') {
                            D_001DBF70((u8)*str);
                            str++;
                        }
                    }
                    goto next_char;
                }

                default:
                    fmt++;
                    break;
            }
            break;
        }

    next_char:;
    }
}
