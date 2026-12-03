/* @orig func_0011E3D0 0x0011E3D0 */
#include "ps2types.h"

static inline u64 ps2_multu(u32 a, u32 b) {
    return (u64)a * (u64)b;
}

extern u8 D_001E7878[];

static inline u64 make_u64(u32 hi, u32 lo) {
    return ((u64)hi << 32) | (u64)lo;
}

/*
 * 64-bit unsigned integer modulo (__umoddi3).
 * Uses 32-bit unsigned division (divu) and the libgcc __clz_tab lookup table at D_001E7878.
 */
u64 __umoddi3(u64 a, u64 b) {
    u32 n1 = (u32)(a >> 32);
    u32 n0 = (u32)a;
    u32 d1 = (u32)(b >> 32);
    u32 d0 = (u32)b;

    if (d1 == 0) {
        u32 bm, bsh;
        u32 r0, r1, q1, q0, m;
        if (n1 < d0) {
            if (d0 < 0x10000) {
                bsh = (d0 < 0x100) ? 0 : 8;
            } else {
                bsh = (d0 < 0x1000000) ? 16 : 24;
            }
            bm = 32 - ((u32)D_001E7878[d0 >> bsh] + bsh);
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
            return (u64)(r0 >> bm);
        } else {
            if (d0 == 0) {
                d0 = 1 / d0;
            }
            if (d0 < 0x10000) {
                bsh = (d0 < 0x100) ? 0 : 8;
            } else {
                bsh = (d0 < 0x1000000) ? 16 : 24;
            }
            bm = 32 - ((u32)D_001E7878[d0 >> bsh] + bsh);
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
            return (u64)(r0 >> bm);
        }
    }

    if (n1 < d1) {
        return make_u64(n1, n0);
    }

    u32 bsh;
    if (d1 < 0x10000) {
        bsh = (d1 < 0x100) ? 0 : 8;
    } else {
        bsh = (d1 < 0x1000000) ? 16 : 24;
    }
    u32 bm = 32 - ((u32)D_001E7878[d1 >> bsh] + bsh);
    if (bm == 0) {
        if (n1 > d1 || n0 >= d0) {
            u32 sub = n0 - d0;
            n1 = (n1 - d1) - (n0 < sub ? 1U : 0U);
            n0 = sub;
        }
        return make_u64(n1, n0);
    }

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
    return make_u64(sub1 >> bm, (sub1 << rb) | (sub0 >> bm));
}
