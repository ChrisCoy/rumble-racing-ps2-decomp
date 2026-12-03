/* @orig func_0011CDE0 0x0011CDE0 */
#include "ps2types.h"

static inline u64 ps2_multu(u32 a, u32 b) {
    return (u64)a * (u64)b;
}

extern u8 D_001E7578[];

// 64-bit signed integer division (__divdi3) implementing Knuth's Algorithm D with radix 2^16
s64 __divdi3(s64 a, s64 b) {
    u32 u1 = (u64)a >> 32;
    u32 u0 = (u32)a;
    u32 v1 = (u64)b >> 32;
    u32 v0 = (u32)b;

    s32 negate = 0;
    if (a < 0) {
        negate = -1;
        u1 = -u1 - (u0 != 0);
        u0 = -u0;
    }
    if ((s32)v1 < 0) {
        negate = ~negate;
        v1 = -v1 - (v0 != 0);
        v0 = -v0;
    }

    u32 q1 = 0;
    u32 q0 = 0;

    if (v1 == 0) {
        if (v0 <= u1) {
            u32 shift_idx;
            if (v0 < 0x10000) {
                shift_idx = (v0 < 0x100) ? 0 : 8;
            } else {
                shift_idx = (v0 < 0x1000000) ? 16 : 24;
            }
            u32 norm = 32 - ((u32)D_001E7578[v0 >> shift_idx] + shift_idx);

            u32 d_hi, d_lo, rem;
            if (norm == 0) {
                rem = u1 - v0;
                q1 = 1;
                d_hi = v0 >> 16;
                d_lo = v0 & 0xffff;
            } else {
                u32 norm_v = v0 << norm;
                u32 norm_u2 = u1 >> (32 - norm);
                u32 norm_u1 = (u1 << norm) | (u0 >> (32 - norm));
                u0 = u0 << norm;

                d_hi = norm_v >> 16;
                d_lo = norm_v & 0xffff;

                u32 q_hat = norm_u2 / d_hi;
                rem = norm_u2 % d_hi;
                u32 prod = q_hat * d_lo;
                rem = (rem << 16) | (norm_u1 >> 16);

                if (rem < prod) {
                    rem += norm_v;
                    q_hat--;
                    if (rem >= norm_v && rem < prod) {
                        rem += norm_v;
                        q_hat--;
                    }
                }
                rem -= prod;

                u32 q_hat2 = rem / d_hi;
                rem = rem % d_hi;
                prod = q_hat2 * d_lo;
                rem = (rem << 16) | (norm_u1 & 0xffff);

                if (rem < prod) {
                    rem += norm_v;
                    q_hat2--;
                    if (rem >= norm_v && rem < prod) {
                        rem += norm_v;
                        q_hat2--;
                    }
                }
                rem -= prod;

                q1 = (q_hat << 16) | q_hat2;
                v0 = norm_v;
            }

            u32 q_hat = rem / d_hi;
            rem = rem % d_hi;
            u32 prod = q_hat * d_lo;
            rem = (rem << 16) | (u0 >> 16);

            if (rem < prod) {
                rem += v0;
                q_hat--;
                if (rem >= v0 && rem < prod) {
                    rem += v0;
                    q_hat--;
                }
            }
            rem -= prod;

            u32 q_hat2 = rem / d_hi;
            rem = rem % d_hi;
            prod = q_hat2 * d_lo;
            rem = (rem << 16) | (u0 & 0xffff);

            if (rem < prod) {
                rem += v0;
                q_hat2--;
                if (rem >= v0 && rem < prod) {
                    rem += v0;
                    q_hat2--;
                }
            }
            q0 = (q_hat << 16) | q_hat2;
        } else {
            u32 shift_idx;
            if (v0 < 0x10000) {
                shift_idx = (v0 < 0x100) ? 0 : 8;
            } else {
                shift_idx = (v0 < 0x1000000) ? 16 : 24;
            }
            u32 norm = 32 - ((u32)D_001E7578[v0 >> shift_idx] + shift_idx);

            if (norm != 0) {
                v0 = v0 << norm;
                u1 = (u1 << norm) | (u0 >> (32 - norm));
                u0 = u0 << norm;
            }

            u32 d_hi = v0 >> 16;
            u32 d_lo = v0 & 0xffff;

            u32 q_hat = u1 / d_hi;
            u32 rem = u1 % d_hi;
            u32 prod = q_hat * d_lo;
            rem = (rem << 16) | (u0 >> 16);

            if (rem < prod) {
                rem += v0;
                q_hat--;
                if (rem >= v0 && rem < prod) {
                    rem += v0;
                    q_hat--;
                }
            }
            rem -= prod;

            u32 q_hat2 = rem / d_hi;
            rem = rem % d_hi;
            prod = q_hat2 * d_lo;
            rem = (rem << 16) | (u0 & 0xffff);

            if (rem < prod) {
                rem += v0;
                q_hat2--;
                if (rem >= v0 && rem < prod) {
                    rem += v0;
                    q_hat2--;
                }
            }
            q0 = (q_hat << 16) | q_hat2;
        }
    } else if (u1 >= v1) {
        u32 shift_idx;
        if (v1 < 0x10000) {
            shift_idx = (v1 < 0x100) ? 0 : 8;
        } else {
            shift_idx = (v1 < 0x1000000) ? 16 : 24;
        }
        u32 norm = 32 - ((u32)D_001E7578[v1 >> shift_idx] + shift_idx);

        if (norm == 0) {
            q0 = 1;
            if (u1 <= v1 && u0 < v0) {
                q0 = 0;
            }
        } else {
            u32 shift_comp = 32 - norm;
            u32 norm_u2 = u1 >> shift_comp;
            u1 = (u1 << norm) | (u0 >> shift_comp);
            u32 norm_v1 = (v1 << norm) | (v0 >> shift_comp);
            u32 d_hi = norm_v1 >> 16;
            u32 d_lo = norm_v1 & 0xffff;

            u32 q_hat = norm_u2 / d_hi;
            u32 rem = norm_u2 % d_hi;
            u32 prod = q_hat * d_lo;
            rem = (rem << 16) | (u1 >> 16);

            if (rem < prod) {
                rem += norm_v1;
                q_hat--;
                if (rem >= norm_v1 && rem < prod) {
                    rem += norm_v1;
                    q_hat--;
                }
            }
            rem -= prod;

            u32 q_hat2 = rem / d_hi;
            rem = rem % d_hi;
            prod = q_hat2 * d_lo;
            rem = (rem << 16) | (u1 & 0xffff);

            if (rem < prod) {
                rem += norm_v1;
                q_hat2--;
                if (rem >= norm_v1 && rem < prod) {
                    rem += norm_v1;
                    q_hat2--;
                }
            }
            rem -= prod;

            q0 = (q_hat << 16) | q_hat2;

            u64 prod64 = ps2_multu(q0, v0 << norm);  /* multu $a1, $t0 */
            u32 prod_hi = prod64 >> 32;
            u32 prod_lo = (u32)prod64;

            if (rem < prod_hi || (rem == prod_hi && (u0 << norm) < prod_lo)) {
                q0--;
            }
        }
    }

    u64 res = ((u64)q1 << 32) | q0;
    if (negate != 0) {
        res = -res;
    }
    return (s64)res;
}
