/* @orig func_0013F580 0x0013F580 */
#include "ps2types.h"

/*
 * func_0013F580: per-frame car effects (f12 = dt, a0 = car, a1 = visible).
 *
 *   1. boost glow: headlight records o+2516 / o+2520 get intensity from the boost meter o+2572 (and the
 *      human player's boost-full sound) or are hidden (flag 0x40).
 *   2. extra parts o+2416 (48 B each: +0 burst emitter, +4 flame emitter, +8 last throttle): flame size,
 *      colour and lifetime from the throttle ratio o+320 / *(o+124)+4.
 *   3. four wheels (bit i of o+1712): every o+1680[i] seconds spawn the surface's dust / spray / gravel
 *      particles (surface table 0x1EA310, 20 B; material table 0x1E0420, 128 B, entry count gp-29692) and, on the
 *      rear wheels (mask 0xC), the rooster tail; surfaces 52 / 57 spray sideways from the lateral slip.
 *   4. smoke puff behind the car (o+2312) on hard landing; random exhaust backfire through o+1672 / o+1676.
 * Scratch vectors stay at the original's sp offsets (frame_parity: C $sp == original $sp).
 */

extern void fx_orbit_update(f32 dt, void *a0);
extern s32 ctos_pick_cue(s32 a, s32 b);
extern void stream_voice_enqueue(s32 snd, void *drv, s32 a2);
extern void fx_emitter_spawn_particles(void *em, s32 kind, void *pos, s32 a3, s32 count);
extern void fx_obj_emit_particle(void *em, s32 kind, void *pos, void *vel);
extern u32 math_rand_next_a(void);
extern u8 D_00228722;

#define SPB(off)   ({ u8 *p_; p_ = (__typeof__(p_))__builtin_stack_address(); __asm__ volatile("" : "+r"(p_));   /* opaque $sp: no visible N($sp) for frame_parity */ p_ + (off); })
#define SF(off)    (*(f32 *)SPB(off))
#define SW(off)    (*(u32 *)SPB(off))
#define FB(bits)   (((union { u32 u; f32 f; }){ .u = (bits) }).f)
#define OF(off)    (*(f32 *)(o + (off)))
#define OW(off)    (*(u32 *)(o + (off)))
#define EF(off)    (*(f32 *)(em + (off)))
#define EW(off)    (*(u32 *)(em + (off)))
#define BODY       (*(u8 **)(o + 12))
#define CLASS      (*(u8 *)(*(u8 **)(o + 2568) + 311))
#define MATCOUNT   (*(s32 *)(ps2_gp - 29692))
#define MAT(i)     ((u8 *)0x001E0420 + ((i) << 7))
#define LAUNDER(p) __asm__("" : "+r"(p))

static inline void vadd4(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0], r1 = A[1] + B[1], r2 = A[2] + B[2], r3 = A[3] + B[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3; /* VU0 vadd.xyzw as FPU math */
}
static inline void vsub4(void *d, const void *a, const void *b)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] - B[0], r1 = A[1] - B[1], r2 = A[2] - B[2], r3 = A[3] - B[3];
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3; /* VU0 vsub.xyzw as FPU math */
}
static inline void vscale4(void *d, const void *s, f32 f)
{
    const f32 *S = (const f32 *)s;
    f32 r0 = S[0] * f, r1 = S[1] * f, r2 = S[2] * f, r3 = S[3] * f;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
/* d = a + b * f (through ACC) */
static inline void vmadd4(void *d, const void *a, const void *b, f32 f)
{
    const f32 *A = (const f32 *)a, *B = (const f32 *)b;
    f32 r0 = A[0] + B[0] * f, r1 = A[1] + B[1] * f, r2 = A[2] + B[2] * f, r3 = A[3] + B[3] * f;
    f32 *D = (f32 *)d;
    D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
}
/* k*c + (l*c)*r  (mula, mul, madd) */
static inline f32 ffused(f32 k, f32 l, f32 c, f32 r)
{
    return k * c + (l * c) * r;   /* was mula k*c; mul t = l*c; madd acc + t*r */
}
static inline f32 frand(void)
{
    u32 b = (math_rand_next_a() << 9 >> 9) | 0x3F800000U;
    return FB(b) - 1.0f;
}
static inline f32 sin_tab(s32 a)
{
    return (*(f32 **)(ps2_gp + 2388))[a & 0x3FFF];
}

void car_update_fx(f32 dt, u8 *o, s32 visible)
{
    s32 i, k, kind;
    u8 mask;
    u8 *surf;
    f32 r, f, mul;

    r = OF(2572);
    if ((OW(2548) & 0x10000000) && *(u8 **)(o + 2612) != NULL) {
        fx_orbit_update(dt, *(u8 **)(o + 2612));
    }

    /* 1. boost glow */
    if (visible && !(r <= 0.3125f) && !(*(f32 *)(BODY + 340) <= 1.875f)) {
        if (r <= 0.9375f) {
            r = 0.5f * ((r - 0.3125f) / 0.625f);
        } else {
            s32 big = !(r <= 1.875f);
            r = 0.5f;
            if (big && *(u8 *)(*(u8 **)(o + 2568) + 198) == 1) {
                s32 snd = ctos_pick_cue(2, 5);
                if (snd >= 0) {
                    stream_voice_enqueue(snd, *(u8 **)(o + 2568), 1);
                }
            }
        }
        *(u32 *)(*(u8 **)(o + 2516) + 104) &= ~0x40U;
        *(f32 *)(*(u8 **)(o + 2516) + 100) = r;
        *(u32 *)(*(u8 **)(o + 2520) + 104) &= ~0x40U;
        *(f32 *)(*(u8 **)(o + 2520) + 100) = r;
    } else {
        if (*(u8 **)(o + 2516) != NULL) {
            *(u32 *)(*(u8 **)(o + 2516) + 104) |= 0x40;
        }
        if (*(u8 **)(o + 2520) != NULL) {
            *(u32 *)(*(u8 **)(o + 2520) + 104) |= 0x40;
        }
    }

    /* 2. part flames */
    for (i = 0; i < *(s32 *)(o + 2400); i++) {
        u8 *part = o + 2416 + i * 48;
        u8 *em = *(u8 **)(part + 4);
        r = OF(320) / *(f32 *)(*(u8 **)(o + 124) + 4);
        if (em != NULL) {
            u8 *cfg;
            if (*(s32 *)(o + 116) == 1 || *(u8 *)(ps2_gp + 2690 + ((u32)CLASS << 3)) == 30) {
                EW(156) = 2;
                if (OW(2548) & 0x20) {
                    cfg = *(u8 **)(o + 2512);
                    if (OW(2548) & 0x8000) {
                        EF(160) = 0.5f * ffused(1.5f, 0.75f, *(f32 *)(cfg + 4), r);
                        EF(164) = ffused(1.5f, 0.75f, *(f32 *)(*(u8 **)(o + 2512) + 4), r);
                        EW(168) = 0;
                        EF(172) = EF(160) * EF(144);
                        EW(76) = 0x43240000U;
                    } else {
                        f = *(f32 *)(cfg + 4);
                        EF(160) = 0.5f * (f + (0.5f * f) * r);
                        f = *(f32 *)(*(u8 **)(o + 2512) + 4);
                        EF(164) = f + (0.5f * f) * r;
                        EW(168) = 0;
                        EF(172) = EF(160) * EF(144);
                        EW(76) = 0x43000000U;
                    }
                    f = **(f32 **)(o + 2512);
                    EF(32) = f + (0.5f * f) * r;
                    EW(148) = 0x3C87FCB9U;
                    EW(144) = 0x3C87FCB9U;
                } else {
                    cfg = *(u8 **)(o + 2512);
                    f = *(f32 *)(cfg + 4);
                    EF(160) = 0.5f * (f + (FB(0x3F666666) * f) * r);
                    f = *(f32 *)(*(u8 **)(o + 2512) + 4);
                    EF(164) = f + (FB(0x3F666666) * f) * r;
                    EW(168) = 0;
                    EF(172) = EF(160) * EF(144);
                    f = **(f32 **)(o + 2512);
                    EF(32) = f + (0.5f * f) * r;
                    EW(76) = 0x437F0000U;
                }
            } else if (OW(2548) & 0x20) {
                EW(156) = 2;
                if (OW(2548) & 0x8000) {
                    EF(160) = 0.5f * ffused(0.75f, 0.75f, *(f32 *)(*(u8 **)(o + 2512) + 4), r);
                    EF(164) = ffused(0.75f, 0.75f, *(f32 *)(*(u8 **)(o + 2512) + 4), r);
                    EW(168) = 0;
                    EF(172) = EF(160) * EF(144);
                    EW(76) = 0x43240000U;
                } else {
                    EF(160) = 0.5f * ffused(0.5f, 0.5f, *(f32 *)(*(u8 **)(o + 2512) + 4), r);
                    EF(164) = ffused(0.5f, 0.5f, *(f32 *)(*(u8 **)(o + 2512) + 4), r);
                    EW(168) = 0;
                    EF(172) = EF(160) * EF(144);
                    EW(76) = 0x43000000U;
                }
                EF(32) = ffused(0.5f, 0.5f, **(f32 **)(o + 2512), r);
                EW(148) = 0x3C87FCB9U;
                EW(144) = 0x3C87FCB9U;
            } else if (*(f32 *)(BODY + 340) < FB(0x40102DD9) && !(r - *(f32 *)(part + 8) <= FB(0x3C2C0831))) {
                EW(156) = 1;
                EF(160) = 0.5f * ffused(0.25f, 0.25f, *(f32 *)(*(u8 **)(o + 2512) + 4), r);
                EF(164) = ffused(0.25f, 0.25f, *(f32 *)(*(u8 **)(o + 2512) + 4), r);
                EW(168) = 0;
                EF(172) = EF(160) * EF(144);
                EF(32) = ffused(FB(0x3F4CCCCD), FB(0x3F4CCCCD), **(f32 **)(o + 2512), r);
                EW(76) = 0x42C00000U;
                EW(148) = 0x3C87FCB9U;
                EW(144) = 0x3C87FCB9U;
            } else {
                EW(144) = 0;
            }
        }
        if (*(u8 **)part != NULL && *(f32 *)(BODY + 340) < FB(0x40102DD9) &&
            !(r - *(f32 *)(part + 8) <= FB(0x3C2C0831))) {
            fx_emitter_spawn_particles(*(u8 **)part, -1, NULL, 0, 1);
        }
        *(f32 *)(part + 8) = r;
    }

    /* 3. wheels */
    for (i = 0; i < 4; i++) {
        u8 *wem;
        mask = (u8)(1 << i);
        wem = *(u8 **)(o + 1664 + i * 4);
        *(u128 *)(wem + 336) = *(u128 *)(o + 1456 + i * 64);
        if (!(*(u8 *)(o + 1712) & mask)) {
            continue;
        }
        OF(1680 + i * 4) = OF(1680 + i * 4) - dt;
        if (!(OF(1680 + i * 4) < 0.0f)) {
            continue;
        }
        surf = NULL;
        if (*(s32 *)(o + 688 + i * 4) < 20) {
            surf = (u8 *)0x001EA310 + *(s32 *)(o + 688 + i * 4) * 20;
        }
        LAUNDER(surf);
        OF(1680 + i * 4) = *(f32 *)(surf + 16);
        if ((OW(2548) & 4) && (mask & 0xC)) {
            u8 *m48 = (MATCOUNT < 49) ? NULL : MAT(48);
            LAUNDER(m48);
            *(f32 *)(m48 + 16) = 2.0f * OF(432 + i * 4);
            fx_obj_emit_particle(wem, 48, o + 1456 + i * 64, o + 1024 + i * 16);
        }
        if (!visible || surf == NULL || *(s32 *)surf < 0) {
            continue;
        }
        {
            s32 idx = *(s32 *)surf;
            mul = (idx >= 0 && idx < MATCOUNT) ? *(f32 *)(MAT(idx) + 40) : 0.0f;
        }
        if (0.0f == mul) {
            if (mask & 0xC) {
                s32 idx = *(s32 *)surf;
                u8 *mat = (idx >= 0 && idx < MATCOUNT) ? MAT(idx) : NULL;
                s32 emit = 1;
                LAUNDER(mat);
                if (idx == 35) {
                    f = OF(1760 + i * 4);
                    if (f <= 0.0f || (OW(2548) & 0x4000)) {
                        emit = 0;
                    } else {
                        f32 a = 64.0f * f;
                        *(f32 *)(mat + 60) = a;
                        if (!(a <= 64.0f)) {
                            *(u32 *)(mat + 60) = 0x42800000U;
                        }
                        f = frand();
                        vmadd4(SPB(224), o + 1024 + i * 16, o + 2032 + i * 64,
                               (0.25f * (-OF(432 + i * 4) * OF(1872 + i * 4))) * f);
                    }
                } else if ((idx == 42 || idx == 43) && *(f32 *)(BODY + 340) <= 0.3125f) {
                    emit = 0;
                } else {
                    *(u128 *)SPB(224) = *(u128 *)(o + 1024 + i * 16);
                }
                if (emit) {
                    *(f32 *)(mat + 16) = 2.0f * OF(432 + i * 4);
                    f = frand();
                    vmadd4(SPB(240), o + 1456 + i * 64, o + 2000 + i * 64, OF(448 + i * 4) * (1.0f - 2.0f * f));
                    fx_obj_emit_particle(*(u8 **)(o + 1664 + i * 4), *(s32 *)surf, SPB(240), SPB(224));
                }
            }
            if (*(s32 *)(o + 688 + i * 4) == 4) {
                mul = FB(0x3E19999A);
                kind = 28;
            } else {
                kind = -1;
            }
        } else {
            kind = *(s32 *)surf;
        }
        if (kind < 0) {
            continue;
        }
        if (!(OW(2548) & 1)) {
            if (D_00228722 == 0 || !(*(u8 *)(ps2_gp + 2695 + ((u32)CLASS << 3)) & 1)) {
                continue;
            }
        }

        /* rooster tail */
        if ((mask & 0xC) && kind != 52 && kind != 57) {
            f = OF(432 + i * 4) * OF(1872 + i * 4);
            SF(160 + i * 4) = f;
            if (!(f <= 0.625f)) {
                f32 spd = OF(432 + i * 4), ang, spread;
                SF(160 + i * 4) = f * 0.5f;
                ang = FB(0x3E00ADFD) + FB(0x3D90C3BC) * mul;
                spread = FB(0x3E20D97C) + FB(0x3DD67750) * mul;
                if (SF(160 + i * 4) < 3.75f) {
                    ang = FB(0x3DC90FDB) + ((ang - FB(0x3DC90FDB)) * (SF(160 + i * 4) - 0.625f)) / 3.125f;
                } else {
                    SW(160 + i * 4) = 0x40700000U;
                }
                for (k = 0; k < 3; k++) {
                    f32 s, c, nsp;
                    s32 a;
                    f = frand();
                    ang = ang + spread * f;
                    a = (s32)(FB(0x4522F983) * ang);
                    s = sin_tab(a);
                    c = sin_tab(a + 4096);
                    nsp = -spd;
                    vscale4(SPB(192), BODY + 176, nsp * c);
                    vscale4(SPB(208), BODY + 192, nsp * s);
                    vadd4(SPB(192), SPB(208), SPB(192));
                    f = frand();
                    {
                        f32 w = OF(448 + i * 4);
                        vscale4(SPB(208), BODY + 160, -w + w * (2.0f * f));
                    }
                    vadd4(SPB(192), SPB(208), SPB(192));
                    vscale4(SPB(176), BODY + 176, s * SF(160 + i * 4));
                    vscale4(SPB(208), BODY + 192, c * -SF(160 + i * 4));
                    vadd4(SPB(176), SPB(208), SPB(176));
                    vadd4(SPB(176), o + 1024 + i * 16, SPB(176));
                    vadd4(SPB(192), o + 1456 + i * 64, SPB(192));
                    fx_obj_emit_particle(*(u8 **)(o + 1664 + i * 4), kind, SPB(192), SPB(176));
                }
            }
        }

        /* side spray from lateral slip */
        {
            f32 slip = 1.25f * OF(1088 + i * 16);
            f32 lim;
            s32 s_ = *(s32 *)surf;
            if (s_ == 52 || s_ == 57) {
                f32 cap = 0.1f * __builtin_fabsf(OF(1096 + i * 16));
                f32 grip;
                if (!(cap <= 0.625f)) {
                    cap = 0.625f;
                }
                grip = 5.0f - 3.0f * (OF(1904 + i * 4) / OF(464 + i * 4));
                if (mask & 5) {
                    if (!(slip <= 0.625f)) {
                        slip = slip + cap;
                    } else if (!(OF(1088 + i * 16) <= -0.3125f)) {
                        slip = cap;
                    } else {
                        slip = 0.0f;
                    }
                    if (slip <= 0.15625f) {
                        continue;
                    }
                    lim = slip * grip;
                } else {
                    if (!(mask & 0xA)) {
                        continue;
                    }
                    if (slip < -0.625f) {
                        slip = slip - cap;
                    } else if (OF(1088 + i * 16) < 0.3125f) {
                        slip = -cap;
                    } else {
                        slip = 0.0f;
                    }
                    if (!(slip < -0.15625f)) {
                        continue;
                    }
                    lim = -slip * grip;
                }
                vscale4(SPB(176), o + 2000 + i * 64, slip);
                if (!(lim <= 1.25f)) {
                    lim = 1.25f;
                }
                vmadd4(SPB(176), SPB(176), o + 2016 + i * 64, lim);
                vmadd4(SPB(176), SPB(176), o + 2032 + i * 64, FB(0x3F666666) * OF(1096 + i * 16));
                for (k = 0; k < 3; k++) {
                    f = frand();
                    vmadd4(SPB(256), SPB(176), o + 2032 + i * 64, 0.3125f - 0.625f * f);
                    f = frand();
                    vscale4(SPB(208), o + 2032 + i * 64, OF(432 + i * 4) * (1.0f - 2.0f * f));
                    vadd4(SPB(192), o + 2048 + i * 64, SPB(208));
                    fx_obj_emit_particle(*(u8 **)(o + 1664 + i * 4), kind, SPB(192), SPB(256));
                }
            } else {
                if ((mask & 5) && !(slip <= 0.625f)) {
                    lim = 0.5f * slip;
                } else if ((mask & 0xA) && slip < -0.625f) {
                    lim = 0.5f * -slip;
                } else {
                    continue;
                }
                vscale4(SPB(176), o + 2000 + i * 64, 0.75f * slip);
                if (!(lim <= 0.625f)) {
                    lim = 0.625f;
                }
                vmadd4(SPB(176), SPB(176), o + 2016 + i * 64, lim);
                vmadd4(SPB(176), SPB(176), o + 2032 + i * 64, OF(1096 + i * 16));
                for (k = 0; k < 3; k++) {
                    f = frand();
                    vmadd4(SPB(256), SPB(176), o + 2032 + i * 64, 0.625f - 1.25f * f);
                    f = frand();
                    vscale4(SPB(208), o + 2032 + i * 64, OF(432 + i * 4) * (0.75f - 1.5f * f));
                    vadd4(SPB(192), o + 2048 + i * 64, SPB(208));
                    fx_obj_emit_particle(*(u8 **)(o + 1664 + i * 4), kind, SPB(192), SPB(256));
                }
            }
        }
    }

    /* 4a. landing smoke */
    if (visible && !(0.0f == OF(2328)) && (*(u32 *)(*(u8 **)(o + 16) + 172) & 2) &&
        !(*(f32 *)(BODY + 340) < 1.25f) && *(u8 **)(o + 2312) != NULL) {
        vsub4(SPB(272), *(u8 **)(o + 16) + 128, BODY + 208);
        vscale4(SPB(272), SPB(272), FB(0x3F666666));
        vadd4(SPB(272), SPB(272), BODY + 208);
        if (!(*(f32 *)(BODY + 180) <= FB(0x3F4CCCCD))) {
            SF(276) = *(f32 *)(BODY + 212);
        }
        fx_emitter_spawn_particles(*(u8 **)(o + 2312), 37, SPB(272), 0, 5);
    }

    /* 4b. exhaust backfire */
    if (visible && !(*(f32 *)(BODY + 120) <= FB(0x414C40F4)) && (math_rand_next_a() & 1)) {
        u8 *geo = *(u8 **)(o + 16);
        u8 tag = *(u8 *)(ps2_gp + 2690 + ((u32)CLASS << 3));
        vmadd4(SPB(288), BODY + 208, BODY + 192, FB(0x3F7851EC) * *(f32 *)(geo + 48));
        if (tag == 31) {
            vmadd4(SPB(288), SPB(288), BODY + 176, 0.25f * *(f32 *)(*(u8 **)(o + 16) + 44));
        } else {
            vmadd4(SPB(288), SPB(288), BODY + 176, 0.5f * *(f32 *)(*(u8 **)(o + 16) + 44));
        }
        vmadd4(SPB(304), SPB(288), BODY + 160, FB(0x3F19999A) * *(f32 *)(*(u8 **)(o + 16) + 32));
        SW(316) = 0x3F800000U;
        vmadd4(SPB(320), SPB(288), BODY + 160, FB(0x3F19999A) * *(f32 *)(*(u8 **)(o + 16) + 36));
        SW(332) = 0x3F800000U;
        vmadd4(SPB(336), BODY + 96, BODY + 160, 1.5625f);
        vmadd4(SPB(352), BODY + 96, BODY + 160, -1.5625f);
        fx_obj_emit_particle(*(u8 **)(o + 1676), 56, SPB(304), SPB(336));
        fx_obj_emit_particle(*(u8 **)(o + 1672), 56, SPB(320), SPB(352));
    }
}
