/* @orig func_00119D20 0x00119D20 */
#include "ps2types.h"

/* Structure representing a multi-precision integer (bignum) */
struct BigInt {
    u32 unk0;
    u32 unk4;
    u32 capacity;   /* offset 0x08 */
    u32 unkC;
    s32 length;     /* offset 0x10 */
    u32 digits[1];  /* offset 0x14 */
};

extern struct BigInt *_Balloc(u32 a0, u32 a1);

/*
 * func_00119D20 (original name: _multiply)
 * Multiplies two multi-precision integers (bignums), allocating a result
 * big-integer of sufficient length and performing base-2^16 digit multiplication.
 */
struct BigInt *_multiply(u32 a0, struct BigInt *a, struct BigInt *b) {
    s32 lenA;
    s32 lenB;
    s32 totalLen;
    struct BigInt *res;
    u32 *resDigits;
    u32 *pRes;
    u32 *pB;
    u32 *pA;
    u32 *endB;
    u32 *endA;
    u32 *curRes;

    lenA = a->length;
    lenB = b->length;

    if (lenA < lenB) {
        struct BigInt *tmp = a;
        a = b;
        b = tmp;
        lenA = a->length;
        lenB = b->length;
    }

    totalLen = lenA + lenB;
    res = _Balloc(a0, a->unk4 + (u32)(a->capacity < (u32)totalLen));
    resDigits = &res->digits[0];

    for (pRes = resDigits; pRes < resDigits + totalLen; pRes++) {
        *pRes = 0;
    }

    pA = &a->digits[0];
    pB = &b->digits[0];
    endA = pA + lenA;
    endB = pB + lenB;
    curRes = resDigits;

    while (pB < endB) {
        u32 bVal = *pB;
        u32 bLo = bVal & 0xffff;
        u32 *nextRes = curRes + 1;

        if (bLo != 0) {
            u32 carry = 0;
            u32 *dst = curRes;
            u32 *src = pA;

            do {
                u32 aVal = *src++;
                u32 curVal = *dst;
                u32 prodLo = (aVal & 0xffff) * bLo + (curVal & 0xffff) + carry;
                *(u16 *)dst = (u16)prodLo;
                u32 prodHi = (aVal >> 16) * bLo + (curVal >> 16) + (prodLo >> 16);
                *((u16 *)dst + 1) = (u16)prodHi;
                carry = prodHi >> 16;
                dst++;
            } while (src < endA);

            *dst = carry;
            bVal = *pB;
        }

        pB++;

        u32 bHi = bVal >> 16;
        if (bHi != 0) {
            u32 dstWord = *curRes;
            u32 lowHalf = dstWord;
            u32 carry = 0;
            u32 *src = pA;
            u32 *dst = curRes;

            do {
                u32 aVal = *src++;
                *(u16 *)dst = (u16)lowHalf;
                u32 prodLo = (aVal & 0xffff) * bHi + (dstWord >> 16) + carry;
                *((u16 *)dst + 1) = (u16)prodLo;
                dst++;
                dstWord = *dst;
                u32 prodHi = (aVal >> 16) * bHi + (dstWord & 0xffff) + (prodLo >> 16);
                carry = prodHi >> 16;
                lowHalf = prodHi;
            } while (src < endA);

            *dst = lowHalf;
        }

        curRes = nextRes;
    }

    pRes = resDigits + totalLen;
    while (totalLen > 0) {
        pRes--;
        if (*pRes != 0) {
            break;
        }
        totalLen--;
    }

    res->length = totalLen;
    return res;
}
