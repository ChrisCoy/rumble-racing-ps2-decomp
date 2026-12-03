/* @orig func_00114BD0 0x00114BD0 */
#include "ps2types.h"

/*
 * __kernel_rem_pio2f: argument reduction for trig functions (single precision),
 * computes x mod pi/2 and returns remainder in y[].
 */

extern f32 floorf(f32); /* func_00115D48 */
extern f32 scalbnf(s32 n, f32 x); /* func_00115E58 */

extern s32 D_001E6F68[];
extern f32 D_001E6F78[];

s32 __kernel_rem_pio2f(f32 *x, f32 *y, s32 e0, s32 nx, s32 prec, s32 *ipio2) {
    s32 jx;
    s32 jv;
    s32 jp;
    s32 jk;
    s32 n;
    s32 i;
    s32 j;
    s32 m;
    s32 q0;
    f32 fw;
    f32 z;
    f32 fv[24];
    f32 q[20];
    u32 iq[20];

    s32 t4 = e0 - 3;
    s32 v0 = (t4 > -1) ? t4 : (e0 + 4);
    s32 s6 = v0 >> 3;
    if (s6 < 0) {
        s6 = 0;
    }

    s32 s1 = nx - 1;
    s32 s2 = e0 - ((s6 + 1) << 3);
    s32 a1 = s6 - s1;
    s32 s4 = D_001E6F68[prec];

    s32 a3 = s1 + s4;
    s32 v0_flag = (s4 < 0);
    s32 v1_flag = (prec < 3);

    if (a3 >= 0) {
        for (i = 0; i <= a3; i++) {
            if (a1 < 0) {
                fv[i] = 0.0f;
            } else {
                fv[i] = (f32)ipio2[a1];
            }
            a1++;
        }
    }

    if (!v0_flag) {
        for (i = 0; i <= s4; i++) {
            f32 sum = 0.0f;
            for (j = 0; j <= s1; j++) {
                sum += x[j] * fv[s1 + i - j];
            }
            q[i] = sum;
        }
    }

    s32 s0 = s4;

loop_entry:
    z = q[s0];
    for (i = s0; i > 0; i--) {
        f32 prev = q[i - 1];
        f32 int_part = (f32)(s32)(z * 0.00390625f);
        f32 frac = z - int_part * 256.0f;
        z = prev + int_part;
        iq[s0 - i] = (u32)(s32)frac;
    }

    z = scalbnf(s2, z);
    q0 = 0;
    z = z - floorf(z * 0.125f) * 8.0f;
    s32 s3 = (s32)z;
    z -= (f32)s3;

    if (s2 > 0) {
        s32 shift = 8 - s2;
        s32 high = (s32)iq[s0 - 1] >> shift;
        s3 += high;
        iq[s0 - 1] -= (high << shift);
        q0 = (s32)iq[s0 - 1] >> (7 - s2);
    } else if (s2 == 0) {
        q0 = (s32)iq[s0 - 1] >> 8;
    } else if (z >= 0.5f) {
        q0 = 2;
    }

    if (q0 > 0) {
        s3++;
        s32 carry = 0;
        for (i = 0; i < s0; i++) {
            s32 val = (s32)iq[i];
            if (carry == 0) {
                if (val != 0) {
                    iq[i] = (u32)(0x100 - val);
                    carry = 1;
                }
            } else {
                iq[i] = (u32)(0xFF - val);
            }
        }

        if (s2 > 0) {
            if (s2 == 1) {
                iq[s0 - 1] &= 0x7F;
            } else if (s2 == 2) {
                iq[s0 - 1] &= 0x3F;
            }
        }

        if (q0 == 2) {
            z = 1.0f - z;
            if (carry != 0) {
                z = z - scalbnf(s2, 1.0f);
            }
        }
    }

    if (z == 0.0f) {
        u32 or_val = 0;
        for (i = s0 - 1; i >= s4; i--) {
            or_val |= iq[i];
        }

        if (or_val == 0) {
            s32 t0 = 1;
            if (iq[s4 - 1] == 0) {
                do {
                    t0++;
                } while (iq[s4 - t0] == 0);
            }
            s32 a0 = s0 + t0;
            s32 a1_idx = s0 + 1;
            s0 = a0;

            for (i = a1_idx; i <= a0; i++) {
                fv[s1 + i] = (f32)ipio2[s6 + i];
                f32 sum = 0.0f;
                for (j = 0; j <= s1; j++) {
                    sum += x[j] * fv[s1 + i - j];
                }
                q[i] = sum;
            }
            goto loop_entry;
        }
    }

    if (z == 0.0f) {
        do {
            s0--;
            s2 -= 8;
        } while (iq[s0] == 0);
    } else {
        z = scalbnf(-s2, z);
        if (z >= 256.0f) {
            f32 int_part = (f32)(s32)(z * 0.00390625f);
            iq[s0] = (u32)(s32)(z - int_part * 256.0f);
            s0++;
            iq[s0] = (u32)(s32)int_part;
            s2 += 8;
        } else {
            iq[s0] = (u32)(s32)z;
        }
    }

    f32 fw_mult = scalbnf(s2, 1.0f);
    for (i = s0; i >= 0; i--) {
        q[i] = fw_mult * (f32)(s32)iq[i];
        fw_mult *= 0.00390625f;
    }

    for (i = s0; i >= 0; i--) {
        f32 sum = 0.0f;
        if (!v0_flag) {
            s32 limit = s0 - i;
            if (limit >= 0) {
                for (j = 0; j <= limit; j++) {
                    sum += D_001E6F78[j] * q[i + j];
                    if (j >= s4) break;
                }
            }
        }
        fv[s0 - i] = sum;
    }

    if (v1_flag) {
        if (prec > 0) {
            f32 sum = 0.0f;
            for (i = s0; i >= 0; i--) {
                sum += fv[i];
            }
            y[0] = (q0 != 0) ? -sum : sum;

            f32 rem = fv[0] - sum;
            for (i = 1; i <= s0; i++) {
                rem += fv[i];
            }
            y[1] = (q0 != 0) ? -rem : rem;
        } else {
            f32 sum = 0.0f;
            for (i = s0; i >= 0; i--) {
                sum += fv[i];
            }
            y[0] = (q0 != 0) ? -sum : sum;
        }
    } else {
        if (prec == 3) {
            for (i = s0; i > 0; i--) {
                f32 a = fv[i - 1];
                f32 b = fv[i];
                f32 sum = a + b;
                fv[i] = b + (a - sum);
                fv[i - 1] = sum;
            }
            for (i = s0; i > 1; i--) {
                f32 a = fv[i - 1];
                f32 b = fv[i];
                f32 sum = a + b;
                fv[i] = b + (a - sum);
                fv[i - 1] = sum;
            }
            f32 sum = 0.0f;
            for (i = s0; i > 1; i--) {
                sum += fv[i];
            }
            if (q0 == 0) {
                y[0] = fv[0];
                y[1] = fv[1];
                y[2] = sum;
            } else {
                y[0] = -fv[0];
                y[1] = -fv[1];
                y[2] = -sum;
            }
        }
    }

    return s3 & 7;
}
