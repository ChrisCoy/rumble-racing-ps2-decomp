/* @orig func_0011D738 0x0011D738 */
#include "ps2types.h"

/*
 * 32x32->64 unsigned multiply (the original's `multu` + mflo/mfhi) in plain C: four 16x16->32 partial
 * products. A plain (u64)a * b becomes a __muldi3 libcall at -O1 with GCC 15.2 -march=r5900, and a 64-bit
 * multiply has no R5900 instruction; 32-bit multiplies (`mult`/`multu` low word) are native.
 */
static inline u64 ps2_multu(u32 a, u32 b) {
    u32 al = a & 0xFFFF, ah = a >> 16, bl = b & 0xFFFF, bh = b >> 16;
    u32 ll = al * bl, lh = al * bh, hl = ah * bl, hh = ah * bh;
    u32 mid = (ll >> 16) + (lh & 0xFFFF) + (hl & 0xFFFF);         /* < 3 * 2^16: no overflow */
    u32 lo = (ll & 0xFFFF) | (mid << 16);
    u32 hi = hh + (lh >> 16) + (hl >> 16) + (mid >> 16);
    return ((u64)hi << 32) | lo;
}

extern u8 D_001E7678[];

static inline u64 make_u64(u32 hi, u32 lo) {
    return ((u64)hi << 32) | (u64)lo;
}

/*
 * 64-bit signed integer modulo (__moddi3).
 * Uses 32-bit unsigned division (divu) and the libgcc __clz_tab lookup table at D_001E7678.
 */
s64 __moddi3(s64 a, s64 b) {
    s32 neg = 0;
    u64 ua = (u64)a;
    u64 ub = (u64)b;

    if (a < 0) {
        neg = -1;
        ua = (u64)(-a);
    }
    if (b < 0) {
        ub = (u64)(-b);
    }

    u32 n1 = (u32)(ua >> 32);
    u32 n0 = (u32)ua;
    u32 d1 = (u32)(ub >> 32);
    u32 d0 = (u32)ub;
    u64 rem;

    if (d1 == 0) {
        u32 bm, bsh;
        u32 r0, r1, q1, q0, m;
        if (n1 < d0) {
            if (d0 < 0x10000) {
                bsh = (d0 < 0x100) ? 0 : 8;
            } else {
                bsh = (d0 < 0x1000000) ? 16 : 24;
            }
            bm = 32 - ((u32)D_001E7678[d0 >> bsh] + bsh);
            if (bm != 0) {
                d0 <<= bm;
                n1 = (n1 << bm) | (n0 >> (32 - bm));
                n0 <<= bm;
            }
            u32 dh = d0 >> 16;
            u32 dl = d0 & 0xFFFF;
            q1 = n1 / dh;
            r1 = n1 % dh;
            m = q1 * dl;
            r1 = (r1 << 16) | (n0 >> 16);
            if (r1 < m) {
                r1 += d0;
                if (r1 >= d0 && r1 < m) {
                    r1 += d0;
                }
            }
            r1 -= m;
            q0 = r1 / dh;
            r0 = r1 % dh;
            m = q0 * dl;
            r0 = (r0 << 16) | (n0 & 0xFFFF);
            if (r0 < m) {
                r0 += d0;
                if (r0 >= d0 && r0 < m) {
                    r0 += d0;
                }
            }
            r0 -= m;
            rem = (u64)(r0 >> bm);
        } else {
            if (d0 == 0) {
                d0 = 1 / d0;
            }
            if (d0 < 0x10000) {
                bsh = (d0 < 0x100) ? 0 : 8;
            } else {
                bsh = (d0 < 0x1000000) ? 16 : 24;
            }
            bm = 32 - ((u32)D_001E7678[d0 >> bsh] + bsh);
            u32 dh, dl;
            if (bm == 0) {
                n1 -= d0;
                dh = d0 >> 16;
                dl = d0 & 0xFFFF;
            } else {
                u32 n2 = n1 >> (32 - bm);
                n1 = (n1 << bm) | (n0 >> (32 - bm));
                n0 <<= bm;
                d0 <<= bm;
                dh = d0 >> 16;
                dl = d0 & 0xFFFF;
                q1 = n2 / dh;
                r1 = n2 % dh;
                m = q1 * dl;
                r1 = (r1 << 16) | (n1 >> 16);
                if (r1 < m) {
                    r1 += d0;
                    if (r1 >= d0 && r1 < m) {
                        r1 += d0;
                    }
                }
                r1 -= m;
                q0 = r1 / dh;
                r0 = r1 % dh;
                m = q0 * dl;
                r0 = (r0 << 16) | (n1 & 0xFFFF);
                if (r0 < m) {
                    r0 += d0;
                    if (r0 >= d0 && r0 < m) {
                        r0 += d0;
                    }
                }
                n1 = r0 - m;
            }
            q1 = n1 / dh;
            r1 = n1 % dh;
            m = q1 * dl;
            r1 = (r1 << 16) | (n0 >> 16);
            if (r1 < m) {
                r1 += d0;
                if (r1 >= d0 && r1 < m) {
                    r1 += d0;
                }
            }
            r1 -= m;
            q0 = r1 / dh;
            r0 = r1 % dh;
            m = q0 * dl;
            r0 = (r0 << 16) | (n0 & 0xFFFF);
            if (r0 < m) {
                r0 += d0;
                if (r0 >= d0 && r0 < m) {
                    r0 += d0;
                }
            }
            r0 -= m;
            rem = (u64)(r0 >> bm);
        }
    } else if (n1 < d1) {
        rem = make_u64(n1, n0);
    } else {
        u32 bsh;
        if (d1 < 0x10000) {
            bsh = (d1 < 0x100) ? 0 : 8;
        } else {
            bsh = (d1 < 0x1000000) ? 16 : 24;
        }
        u32 bm = 32 - ((u32)D_001E7678[d1 >> bsh] + bsh);
        if (bm == 0) {
            if (n1 > d1 || n0 >= d0) {
                u32 sub = n0 - d0;
                n1 = (n1 - d1) - (n0 < sub ? 1U : 0U);
                n0 = sub;
            }
            rem = make_u64(n1, n0);
        } else {
            u32 rb = 32 - bm;
            u32 n2 = n1 >> rb;
            n1 = (n1 << bm) | (n0 >> rb);
            n0 <<= bm;
            d1 = (d1 << bm) | (d0 >> rb);
            d0 <<= bm;
            u32 dh = d1 >> 16;
            u32 dl = d1 & 0xFFFF;
            u32 q1 = n2 / dh;
            u32 r1 = n2 % dh;
            u32 m = q1 * dl;
            r1 = (r1 << 16) | (n1 >> 16);
            if (r1 < m) {
                q1--;
                r1 += d1;
                if (r1 >= d1 && r1 < m) {
                    q1--;
                    r1 += d1;
                }
            }
            r1 -= m;
            u32 q0 = r1 / dh;
            u32 r0 = r1 % dh;
            m = q0 * dl;
            r0 = (r0 << 16) | (n1 & 0xFFFF);
            if (r0 < m) {
                q0--;
                r0 += d1;
                if (r0 >= d1 && r0 < m) {
                    q0--;
                    r0 += d1;
                }
            }
            n1 = r0 - m;
            u32 q = (q1 << 16) | q0;
            u64 prod = ps2_multu(q, d0);  /* multu $v0, $t0 */
            u32 p1 = (u32)(prod >> 32);
            u32 p0 = (u32)prod;
            if (n1 < p1 || (n1 == p1 && n0 < p0)) {
                u32 sub = p0 - d0;
                p1 = (p1 - d1) - (p0 < sub ? 1U : 0U);
                p0 = sub;
            }
            u32 sub0 = n0 - p0;
            u32 sub1 = (n1 - p1) - (n0 < sub0 ? 1U : 0U);
            rem = make_u64(sub1 >> bm, (sub1 << rb) | (sub0 >> bm));
        }
    }

    if (neg != 0) {
        rem = (u64)(-(s64)rem);
    }
    return (s64)rem;
}
