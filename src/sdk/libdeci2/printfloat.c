/* @orig func_0010AE38 0x0010AE38 */
#include "ps2types.h"

/*
 * func_0010AE38 (printfloat)
 *
 * Formats/prints a floating-point number (passed as 64-bit double/extended representation or custom float representation)
 * Handles negative sign check, normalizes exponent/scale by powers of 10, converts digits,
 * and prints out the formatted parts via func_0010B568 and a putchar function pointer at D_001DBF70.
 */

extern void (*D_001DBF70)(s32);
extern u64 D_001E6408;
extern u64 D_001E6410;
extern u64 D_001E6418;
extern u8 D_001E63F0[];
extern u8 D_001E63F8[];
extern u8 D_001E6400[];

extern s32 ftoi(u64);
extern void kprintf(void *, ...);
extern u64 __fixunsdfdi(u64);
extern u64 dpsub(u64, u64);
extern u64 dpmul(u64, u64);
extern u64 dpdiv(u64, u64);
extern s32 dpcmp(u64, u64);

void printfloat(u64 val) {
    s32 exp = 0;
    u64 ten = 0x4024000000000000ULL;
    u64 one = 0x3FF0000000000000ULL;
    u64 temp;

    if (dpcmp(val, 0) < 0) {
        val = dpsub(0, val);
        D_001DBF70('-');
    }

    if (dpcmp(val, D_001E6408) < 0) {
        while (dpcmp(val, D_001E6410) < 0) {
            exp--;
            val = dpmul(val, ten);
        }
    } else {
        if (dpcmp(val, one) >= 0) {
            do {
                exp++;
                val = dpdiv(val, ten);
            } while (dpcmp(val, one) >= 0);
        }
    }

    temp = dpmul(val, D_001E6418);
    temp = __fixunsdfdi(temp);
    kprintf(D_001E63F0, ftoi(temp));

    if (exp >= 0) {
        kprintf(D_001E63F8, exp);
    } else {
        kprintf(D_001E6400, exp);
    }
}
