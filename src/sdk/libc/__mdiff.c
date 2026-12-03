/* @orig func_0011A230 0x0011A230 */
#include "ps2types.h"

/* Forward declarations */
typedef struct BigInt {
    u32 unk0;
    s32 capacity;   /* offset 0x04 */
    u32 unk8;
    s32 sign;       /* offset 0x0c */
    s32 size;       /* offset 0x10 */
    u32 digits[1];  /* offset 0x14 */
} BigInt;

extern BigInt *_Balloc(void *ctx, s32 capacity);
extern s32 __mcmp(BigInt *a, BigInt *b);

/*
 * func_0011A230 (__mdiff)
 * Computes difference (subtraction) of two big integers |a| - |b|,
 * handling signs and multiple-precision borrowing in 16-bit halves.
 */
BigInt *__mdiff(void *ctx, BigInt *a, BigInt *b) {
    s32 cmp;
    s32 sign;
    BigInt *res;
    u32 *a_ptr;
    u32 *b_ptr;
    u32 *res_ptr;
    u32 *a_end;
    u32 *b_end;
    s32 borrow;
    s32 a_size;

    cmp = __mcmp(a, b);
    if (cmp == 0) {
        res = _Balloc(ctx, 0);
        res->size = 1;
        res->digits[0] = 0;
        return res;
    }

    sign = 0;
    if (cmp < 0) {
        BigInt *tmp = a;
        sign = 1;
        a = b;
        b = tmp;
    }

    res = _Balloc(ctx, a->capacity);
    res->sign = sign;

    a_ptr = a->digits;
    b_ptr = b->digits;
    res_ptr = res->digits;
    borrow = 0;

    a_size = a->size;
    a_end = a_ptr + a_size;
    b_end = b_ptr + b->size;

    do {
        u32 a_val = *a_ptr++;
        u32 b_val = *b_ptr++;
        s32 low = (s32)(a_val & 0xffff) - (s32)(b_val & 0xffff) + borrow;
        s32 high = (s32)(a_val >> 16) - (s32)(b_val >> 16) + (low >> 16);

        *(u16 *)res_ptr = (u16)low;
        *((u16 *)res_ptr + 1) = (u16)high;
        borrow = high >> 16;
        res_ptr++;
    } while (b_ptr < b_end);

    res_ptr--;
    while (a_ptr < a_end) {
        u32 a_val = *a_ptr++;
        s32 low = (s32)(a_val & 0xffff) + borrow;
        s32 high = (s32)(a_val >> 16) + (low >> 16);

        res_ptr++;
        *(u16 *)res_ptr = (u16)low;
        *((u16 *)res_ptr + 1) = (u16)high;
        borrow = high >> 16;
    }

    while (*res_ptr == 0) {
        res_ptr--;
        a_size--;
    }
    res->size = a_size;

    return res;
}
