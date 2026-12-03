/* @orig func_0011ED20 0x0011ED20 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void __unpack_d(const u64 *src, void *dst);
extern void *_fpadd_parts_d(void *a, void *b, void *dst);
extern u64 __pack_d(void *val);

/*
 * func_0011ED20 (dpadd)
 *
 * Performs software double-precision floating point addition on two 64-bit values.
 * Unpacks the two 64-bit inputs into intermediate representations (likely unpacked float/double structs),
 * adds them using func_0011EAE0, and packs the result back into a 64-bit value using func_0011E910.
 */
u64 dpadd(u64 a, u64 b) {
    u8 bufA[32];
    u8 bufB[32];
    u8 bufRes[32];
    u64 valA = a;
    u64 valB = b;
    void *res;

    __unpack_d(&valA, bufA);
    __unpack_d(&valB, bufB);
    res = _fpadd_parts_d(bufA, bufB, bufRes);
    return __pack_d(res);
}
