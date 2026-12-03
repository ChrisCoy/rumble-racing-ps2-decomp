/* @orig func_0011A818 0x0011A818 */
#include "ps2types.h"

/*
 * Callee func_0011EDE0:
 * Multiplies or performs an operation on 64-bit float / double representation.
 */
extern u64 dpmul(u64 a, u64 b);

/* Table of 64-bit double constants (powers of 10) */
extern u64 D_001E7258[];

/*
 * func_0011A818 (_mprec_log10)
 *
 * Computes 10.0^n as a 64-bit double representation.
 * For n < 24 (0x18), loads from a precomputed table D_001E7258.
 * For n >= 24, initializes to 1.0 (0x3FF0000000000000ULL) and repeatedly
 * multiplies by 10.0 (0x4024000000000000ULL) via func_0011EDE0.
 */
u64 _mprec_log10(s32 n) {
    /* 0xffc0 << (32 + 14) = 0x3ff0000000000000 (1.0 in IEEE-754 double) */
    u64 result = 0x3FF0000000000000ULL;

    if (n < 24) {
        return D_001E7258[n];
    }

    if (n > 0) {
        do {
            /* 0x8048 << (32 + 15) = 0x4024000000000000 (10.0 in IEEE-754 double) */
            result = dpmul(result, 0x4024000000000000ULL);
            n--;
        } while (n > 0);
    }

    return result;
}
