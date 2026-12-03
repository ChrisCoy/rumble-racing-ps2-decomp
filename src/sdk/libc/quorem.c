/* @orig func_001166D0 0x001166D0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 __mcmp(void *a, void *b);

/*
 * Large integer / bignum structure
 * Offset 0x10 is size/length (in 32-bit words), followed by array of words at offset 0x14.
 */
struct BigInt {
    u8 pad[16];
    s32 len;
    u32 words[];
};

/**
 * func_001166D0 (quorem):
 * Computes quotient/remainder step of multi-precision division of bignum `a` by bignum `b`.
 * Estimates quotient digit q = a->words[len - 1] / (b->words[len - 1] + 1).
 * Subtracts q * b from a, normalizes length of a, then if a >= b (checked via func_0011A1C8),
 * subtracts b once more from a, adjusts quotient digit, and normalizes length again.
 */
s32 quorem(struct BigInt *a, struct BigInt *b) {
    s32 b_len = b->len;
    s32 q = 0;

    if (a->len < b_len) {
        return 0;
    }

    s32 n = b_len - 1;
    u32 *b_words = b->words;
    u32 *a_words = a->words;
    u32 *b_top_ptr = &b_words[n];
    u32 *a_top_ptr = &a_words[n];

    u32 b_top = *b_top_ptr + 1;
    u32 a_top = *a_top_ptr;

    q = a_top / b_top;

    if (q != 0) {
        s32 borrow = 0;
        u32 carry = 0;
        u32 *b_ptr = b_words;
        u32 *a_ptr = a_words;

        do {
            u32 b_val = *b_ptr++;
            u32 a_val = *a_ptr;

            u32 prod_lo = (b_val & 0xFFFF) * q + carry;
            u32 prod_hi = (b_val >> 16) * q + (prod_lo >> 16);

            s32 diff_lo = (s32)((a_val & 0xFFFF) - (prod_lo & 0xFFFF)) + borrow;
            s32 diff_hi = (s32)((a_val >> 16) - (prod_hi & 0xFFFF)) + (diff_lo >> 16);

            *(u16 *)a_ptr = (u16)diff_lo;
            *((u16 *)a_ptr + 1) = (u16)diff_hi;

            carry = prod_hi >> 16;
            borrow = diff_hi >> 16;
            a_ptr++;
        } while (b_ptr <= b_top_ptr);

        if (a_top == 0) {
            while (--a_top_ptr > a_words) {
                --n;
                if (*a_top_ptr != 0) {
                    a->len = n;
                    goto compare;
                }
            }
            a->len = n;
        }
    }

compare:
    if (__mcmp(a, b) >= 0) {
        q++;
        s32 borrow = 0;
        u32 carry = 0;
        u32 *b_ptr = b_words;
        u32 *a_ptr = a_words;

        do {
            u32 b_val = *b_ptr++;
            u32 a_val = *a_ptr;

            u32 sum_lo = (b_val & 0xFFFF) + carry;
            u32 sum_hi = (b_val >> 16) + (sum_lo >> 16);

            s32 diff_lo = (s32)((a_val & 0xFFFF) - (sum_lo & 0xFFFF)) + borrow;
            s32 diff_hi = (s32)((a_val >> 16) - (sum_hi & 0xFFFF)) + (diff_lo >> 16);

            *(u16 *)a_ptr = (u16)diff_lo;
            *((u16 *)a_ptr + 1) = (u16)diff_hi;

            carry = sum_hi >> 16;
            borrow = diff_hi >> 16;
            a_ptr++;
        } while (b_ptr <= b_top_ptr);

        a_top_ptr = &a_words[n];
        if (*a_top_ptr == 0) {
            while (--a_top_ptr > a_words) {
                --n;
                if (*a_top_ptr != 0) {
                    a->len = n;
                    return q;
                }
            }
            a->len = n;
        }
    }

    return q;
}
