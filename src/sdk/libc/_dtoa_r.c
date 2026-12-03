/* @orig func_001168E8 0x001168E8 */
#include "ps2types.h"

struct Reent;
struct Bigint;

extern void _Bfree(struct Reent *reent, struct Bigint *block); /* func_00119910 */
extern s32 dpcmp(u64, u64); /* func_0011F308 */
extern struct Bigint *_d2b(struct Reent *, u64, s32 *, s32 *); /* func_0011A5D8 */
extern u64 litodp(s32); /* func_0011F358 */
extern u64 dpadd(u64, u64); /* func_0011ED20 */
extern u64 dpsub(u64, u64); /* func_0011ED78 */
extern u64 dpmul(u64, u64); /* func_0011EDE0 */
extern s32 dptoli(u64); /* func_0011F410 */
extern void *_Balloc(struct Reent *, s32); /* func_00119868 */
extern struct Bigint *_i2b(struct Reent *, s32); /* func_00119CE8 */
extern struct Bigint *_pow5mult(struct Reent *, struct Bigint *, s32); /* func_00119F50 */
extern struct Bigint *_multiply(struct Reent *, struct Bigint *, struct Bigint *); /* func_00119D20 */
extern s32 _hi0bits(u32); /* func_00119BA0 */
extern struct Bigint *_lshift(struct Reent *, struct Bigint *, s32); /* func_0011A050 */
extern s32 __mcmp(struct Bigint *, struct Bigint *); /* func_0011A1C8 */
extern struct Bigint *_multadd(struct Reent *, struct Bigint *, s32, s32); /* func_00119940 */
extern void memcpy(void *, void *, s32); /* func_001195E0 */
extern s32 quorem(struct Bigint *, struct Bigint *); /* func_001166D0 */
extern struct Bigint *__mdiff(struct Reent *, struct Bigint *, struct Bigint *); /* func_0011A230 */
extern u64 dpdiv(u64, u64); /* func_0011F088 */

extern char D_001E71A0[];
extern char D_001E71B0[];
extern char D_001E71B8[];
extern char D_001E71B9[];
extern u64 D_001E71C0;
extern u64 D_001E71C8;
extern u64 D_001E71D0;
extern u64 D_001E7258[];
extern u64 D_001E7320[];
extern u64 D_001E7340;

char *_dtoa_r(struct Reent *reent, u64 d_val, s32 mode, s32 ndigits, s32 *decpt, s32 *sign, char **rve) {
    u32 *r_ptr = (u32 *)reent;
    u32 *old_res = (u32 *)r_ptr[0x10];
    u32 hi_word;
    s32 bbits, be, i, j, k, k_check, k0, denorm, ieps, ilim, ilim0, ilim1, leftright, try_quick;
    s32 b2, b5, s2, s5, m2, m5, spec_case, dig;
    u64 d2, ds, eps;
    char *s0, *s;
    struct Bigint *b, *S, *mhi, *mlo, *b1;

    if (old_res != (u32 *)0) {
        old_res[1] = r_ptr[0x11];
        old_res[2] = 1 << (r_ptr[0x11] & 0x1F);
        _Bfree(reent, (struct Bigint *)old_res);
        r_ptr[0x10] = 0;
    }

    hi_word = (u32)(d_val >> 32);
    if ((s32)hi_word < 0) {
        *sign = 1;
        hi_word &= 0x7FFFFFFF;
        d_val = (d_val & 0xFFFFFFFFULL) | ((u64)hi_word << 32);
    } else {
        *sign = 0;
    }

    if ((hi_word & 0x7FF00000) == 0x7FF00000) {
        *decpt = 9999;
        s0 = ((d_val & 0xFFFFFFFFFFFFFULL) == 0) ? D_001E71A0 : D_001E71B0;
        if (rve != (char **)0) {
            *rve = (s0[3] != 0) ? (s0 + 8) : (s0 + 3);
        }
        return s0;
    }

    if (dpcmp(d_val, 0) == 0) {
        *decpt = 1;
        if (rve != (char **)0) {
            *rve = D_001E71B9;
        }
        return D_001E71B8;
    }

    b = _d2b(reent, d_val, &be, &bbits);
    i = (hi_word >> 20) & 0x7FF;
    if (i != 0) {
        d2 = (d_val & 0xFFFFFFFFFFFFFULL) | 0x3FF0000000000000ULL;
        i -= 0x3FF;
        denorm = 0;
    } else {
        i = bbits + be + 0x432;
        if (i > 32) {
            j = (hi_word << (64 - i)) | ((u32)d_val >> (i - 32));
        } else {
            j = (u32)d_val << (32 - i);
        }
        d2 = litodp(j);
        if (j < 0) {
            d2 = dpadd(d2, 0x41F0000000000000ULL);
        }
        d2 -= 0x01F0000000000000ULL;
        i = bbits + be - 1;
        denorm = 1;
    }

    ds = dpadd(dpmul(dpsub(d2, 0x3FF8000000000000ULL), D_001E71C0), D_001E71C8);
    ds = dpadd(ds, dpmul(litodp(i), D_001E71D0));
    k = dptoli(ds);
    if (dpcmp(ds, 0) < 0 && dpcmp(ds, litodp(k)) != 0) {
        k--;
    }
    k_check = 1;
    if (k >= 0 && k <= 22) {
        if (dpcmp(d_val, D_001E7258[k]) < 0) {
            k--;
        }
        k_check = 0;
    }

    j = bbits - i - 1;
    if (j >= 0) {
        b2 = 0;
        s2 = j;
    } else {
        b2 = -j;
        s2 = 0;
    }
    if (k >= 0) {
        b5 = 0;
        s5 = k;
        s2 += k;
    } else {
        b2 -= k;
        b5 = -k;
        s5 = 0;
    }

    if (mode < 0 || mode > 9) mode = 0;
    try_quick = 1;
    if (mode > 5) {
        mode -= 4;
        try_quick = 0;
    }
    leftright = 1;
    ilim = ilim1 = -1;
    switch (mode) {
    case 0:
    case 1:
        i = 18;
        ndigits = 0;
        break;
    case 2:
        leftright = 0;
        /* fallthrough */
    case 4:
        if (ndigits <= 0) ndigits = 1;
        ilim = ilim1 = i = ndigits;
        break;
    case 3:
        leftright = 0;
        /* fallthrough */
    case 5:
        i = ndigits + k + 1;
        ilim = i;
        ilim1 = i - 1;
        if (i <= 0) i = 1;
        break;
    }

    j = 4;
    r_ptr[0x11] = 0;
    while (j + 20 <= i) {
        j <<= 1;
        r_ptr[0x11] += 1;
    }
    s0 = (char *)_Balloc(reent, r_ptr[0x11]);
    r_ptr[0x10] = (u32)s0;
    s = s0;

    if (ilim >= 0 && ilim <= 14 && try_quick) {
        i = 0;
        d2 = d_val;
        ilim0 = ilim;
        k0 = k;
        ieps = 2;
        if (k > 0) {
            ds = D_001E7258[k & 0xF];
            j = k >> 4;
            if (j & 0x10) {
                j &= 0xF;
                d_val = dpdiv(d_val, D_001E7340);
                ieps++;
            }
            for (i = 0; j != 0; i++, j >>= 1) {
                if (j & 1) {
                    ieps++;
                    ds = dpmul(ds, D_001E7320[i]);
                }
            }
            d_val = dpdiv(d_val, ds);
        } else if ((j = -k) != 0) {
            d_val = dpmul(D_001E7258[j & 0xF], d_val);
            for (i = 0, j >>= 4; j != 0; i++, j >>= 1) {
                if (j & 1) {
                    ieps++;
                    d_val = dpmul(D_001E7320[i], d_val);
                }
            }
        }
        if (k_check && dpcmp(d_val, 0x3FF0000000000000ULL) < 0 && ilim > 0) {
            if (ilim1 <= 0) goto fast_failed;
            ilim = ilim1;
            k--;
            d_val = dpmul(0x4024000000000000ULL, d_val);
            ieps++;
        }
        eps = dpadd(dpmul(litodp(ieps), d_val), 0x401C000000000000ULL);
        eps -= 0x0340000000000000ULL;
        if (ilim == 0) {
            S = mhi = (struct Bigint *)0;
            d_val = dpsub(d_val, 0x4014000000000000ULL);
            if (dpcmp(d_val, eps) > 0) goto one_digit;
            if (dpcmp(d_val, dpsub(0, eps)) < 0) goto no_digits;
            goto fast_failed;
        }
        if (leftright) {
            eps = dpsub(dpdiv(0x3FE0000000000000ULL, D_001E7258[ilim - 1]), eps);
            for (i = 0;;) {
                dig = dptoli(d_val);
                d_val = dpsub(d_val, litodp(dig));
                *s++ = '0' + dig;
                if (dpcmp(d_val, eps) < 0) {
                    k++;
                    goto ret;
                }
                if (dpcmp(dpsub(0x3FF0000000000000ULL, d_val), eps) < 0) {
                    goto bump_up;
                }
                if (++i >= ilim) break;
                eps = dpmul(0x4024000000000000ULL, eps);
                d_val = dpmul(0x4024000000000000ULL, d_val);
            }
        } else {
            eps = dpmul(D_001E7258[ilim - 1], eps);
            for (i = 1;; i++, d_val = dpmul(0x4024000000000000ULL, d_val)) {
                dig = dptoli(d_val);
                d_val = dpsub(d_val, litodp(dig));
                *s++ = '0' + dig;
                if (i == ilim) {
                    if (dpcmp(d_val, dpadd(0x3FE0000000000000ULL, eps)) > 0) {
                        goto bump_up;
                    } else if (dpcmp(d_val, dpsub(0x3FE0000000000000ULL, eps)) < 0) {
                        while (*--s == '0');
                        s++;
                        k++;
                        goto ret;
                    }
                    break;
                }
            }
        }
        fast_failed:
        s = s0;
        d_val = d2;
        k = k0;
        ilim = ilim0;
    }

    if (be >= 0 && k <= 14) {
        ds = D_001E7258[k];
        if (ndigits < 0 && ilim <= 0) {
            S = mhi = (struct Bigint *)0;
            if (ilim < 0 || dpcmp(d_val, dpmul(ds, 0x4014000000000000ULL)) <= 0) goto no_digits;
            goto one_digit;
        }
        for (i = 1;; i++) {
            dig = dptoli(dpdiv(d_val, ds));
            d_val = dpsub(d_val, dpmul(litodp(dig), ds));
            *s++ = '0' + dig;
            if (i == ilim) {
                d_val = dpadd(d_val, d_val);
                j = dpcmp(d_val, ds);
                if (j > 0 || (j == 0 && (dig & 1))) {
                    bump_up:
                    while (*--s == '9') {
                        if (s == s0) {
                            k++;
                            *s = '0';
                            break;
                        }
                    }
                    ++*s++;
                }
                break;
            }
            d_val = dpmul(0x4024000000000000ULL, d_val);
            if (dpcmp(d_val, 0) == 0) break;
        }
        k++;
        goto ret;
    }

    m2 = b2;
    m5 = b5;
    mhi = mlo = (struct Bigint *)0;
    if (leftright) {
        if (mode < 2) {
            i = denorm ? (be + 0x433) : (54 - bbits);
        } else {
            j = ilim - 1;
            if (m5 >= j) {
                m5 -= j;
            } else {
                j -= m5;
                b5 += j;
                s5 += j;
                m5 = 0;
            }
            i = ilim;
            if (i < 0) {
                m2 -= i;
                i = 0;
            }
        }
        b2 += i;
        s2 += i;
        mhi = _i2b(reent, 1);
    }
    if (m2 > 0 && s2 > 0) {
        i = (m2 < s2) ? m2 : s2;
        b2 -= i;
        m2 -= i;
        s2 -= i;
    }
    if (b5 > 0) {
        if (leftright) {
            if (m5 > 0) {
                mhi = _pow5mult(reent, mhi, m5);
                b1 = _multiply(reent, mhi, b);
                _Bfree(reent, b);
                b = b1;
            }
            if ((j = b5 - m5) != 0) {
                b = _pow5mult(reent, b, j);
            }
        } else {
            b = _pow5mult(reent, b, b5);
        }
    }
    S = _i2b(reent, 1);
    if (s5 > 0) S = _pow5mult(reent, S, s5);

    spec_case = 0;
    if (mode < 2 && (d_val & 0xFFFFFFFFFFFFFULL) == 0 && ((hi_word & 0x7FF00000) != 0)) {
        b2++;
        s2++;
        spec_case = 1;
    }

    i = (s5 != 0) ? (32 - _hi0bits(((u32 *)S)[5 + ((s32 *)S)[4] - 1])) : 1;
    i = (i + s2) & 0x1F;
    if (i != 0) i = 32 - i;
    if (i > 4) {
        i -= 4;
        b2 += i;
        m2 += i;
        s2 += i;
    } else if (i < 4) {
        i += 28;
        b2 += i;
        m2 += i;
        s2 += i;
    }
    if (b2 > 0) b = _lshift(reent, b, b2);
    if (s2 > 0) S = _lshift(reent, S, s2);
    if (k_check && __mcmp(b, S) < 0) {
        k--;
        b = _multadd(reent, b, 10, 0);
        if (leftright) mhi = _multadd(reent, mhi, 10, 0);
        ilim = ilim1;
    }
    if (ilim <= 0 && mode > 2) {
        if (ilim < 0 || __mcmp(b, S = _multadd(reent, S, 5, 0)) <= 0) {
            no_digits:
            k = -ndigits;
            goto ret1;
        }
        one_digit:
        *s++ = '1';
        k += 2;
        goto ret1;
    }
    if (leftright) {
        if (m2 > 0) mhi = _lshift(reent, mhi, m2);
        mlo = mhi;
        if (spec_case) {
            mhi = (struct Bigint *)_Balloc(reent, ((s32 *)mlo)[1]);
            memcpy((u8 *)mhi + 12, (u8 *)mlo + 12, ((s32 *)mlo)[4] * 4 + 8);
            mhi = _lshift(reent, mhi, 1);
        }
        for (i = 1;; i++) {
            dig = quorem(b, S) + '0';
            j = __mcmp(b, mlo);
            b1 = __mdiff(reent, S, mhi);
            k_check = (((s32 *)b1)[3] == 0) ? __mcmp(b, b1) : 1;
            _Bfree(reent, b1);
            if (k_check == 0 && mode == 0 && !(d_val & 1)) {
                if (dig == '9') goto round_9_up;
                if (j > 0) dig++;
                *s++ = dig;
                k++;
                goto ret1;
            }
            if (j < 0 || (j == 0 && mode == 0 && !(d_val & 1))) {
                if (k_check > 0) {
                    b = _lshift(reent, b, 1);
                    j = __mcmp(b, S);
                    if (j > 0 || (j == 0 && (dig & 1))) {
                        if (dig++ == '9') goto round_9_up;
                    }
                }
                *s++ = dig;
                k++;
                goto ret1;
            }
            if (k_check > 0) {
                if (dig == '9') {
                    round_9_up:
                    *s++ = '9';
                    goto roundoff;
                }
                *s++ = dig + 1;
                k++;
                goto ret1;
            }
            *s++ = dig;
            if (i == ilim) break;
            b = _multadd(reent, b, 10, 0);
            if (mlo == mhi) {
                mlo = mhi = _multadd(reent, mhi, 10, 0);
            } else {
                mlo = _multadd(reent, mlo, 10, 0);
                mhi = _multadd(reent, mhi, 10, 0);
            }
        }
    } else {
        for (i = 1;; i++) {
            *s++ = dig = quorem(b, S) + '0';
            if (i >= ilim) break;
            b = _multadd(reent, b, 10, 0);
        }
    }

    b = _lshift(reent, b, 1);
    j = __mcmp(b, S);
    if (j > 0 || (j == 0 && (dig & 1))) {
        roundoff:
        while (*--s == '9') {
            if (s == s0) {
                k += 2;
                *s++ = '1';
                goto ret1;
            }
        }
        ++*s++;
    } else {
        while (*--s == '0');
        s++;
    }
    k++;

ret1:
    _Bfree(reent, S);
    if (mhi != (struct Bigint *)0) {
        if (mlo != (struct Bigint *)0 && mlo != mhi) {
            _Bfree(reent, mlo);
        }
        _Bfree(reent, mhi);
    }
ret:
    _Bfree(reent, b);
    *s = 0;
    *decpt = k;
    if (rve != (char **)0) {
        *rve = s;
    }
    return s0;
}
