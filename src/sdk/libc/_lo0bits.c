/* @orig func_00119C28 0x00119C28 */
#include "ps2types.h"

/*
 * func_00119C28 (_lo0bits)
 *
 * Counts and strips trailing zero bits (finds the number of low zero bits)
 * from a 32-bit unsigned integer pointed to by pVal, shifting *pVal right
 * by that count so that the least significant bit becomes 1 (or 0 if input was 0).
 * If the value is 0, returns 32 (0x20).
 */
s32 _lo0bits(u32 *pVal) {
    u32 val = *pVal;
    s32 count;

    if ((val & 7) == 0) {
        count = 0;
        if ((val & 0xffff) == 0) {
            count = 16;
            val >>= 16;
        }
        if ((val & 0xff) == 0) {
            count += 8;
            val >>= 8;
        }
        if ((val & 0xf) == 0) {
            count += 4;
            val >>= 4;
        }
        if ((val & 3) == 0) {
            count += 2;
            val >>= 2;
        }
        if ((val & 1) != 0) {
            *pVal = val;
            return count;
        }
        count += 1;
        val >>= 1;
        if (val == 0) {
            return 32;
        }
        *pVal = val;
        return count;
    }

    if ((val & 1) != 0) {
        return 0;
    }

    if ((val & 2) == 0) {
        *pVal = val >> 2;
        return 2;
    }

    *pVal = val >> 1;
    return 1;
}
