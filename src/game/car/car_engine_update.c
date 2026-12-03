/* @orig func_00136780 0x00136780 */
#include "ps2types.h"

/*
 * func_00136780
 *
 * Engine / transmission RPM, gear shifting, and torque simulation update.
 * Updates vehicle RPM, gear selection, shift timers, and torque response based on
 * throttle inputs and transmission configuration.
 */
f32 car_engine_update(f32 dt, u8 *car, u8 *trans) {
    f32 rpm;
    u8 *transData;
    f32 gearRatio;
    u8 *polyEntry;
    f32 f1;
    f32 f2;
    f32 f3;
    f32 f4;
    f32 f5;
    f32 f6;
    f32 f7;
    s32 rpmIdx;
    s8 gear;
    s32 mode;

    rpm = *(f32 *)(trans + 0xcc);
    transData = *(u8 **)(trans + 8);
    gearRatio = *(f32 *)(trans + 4);

    rpmIdx = (s32)(rpm / 1000.0f);
    polyEntry = trans + (rpmIdx * 3) * 4;

    f1 = *(f32 *)(transData + 0x18);
    f3 = *(f32 *)(polyEntry + 0xc);
    f5 = *(f32 *)(polyEntry + 0x10);
    f6 = *(f32 *)(polyEntry + 0x14);

    /* mul.s; mula.s; madd.s; add.s */
    f2 = f6 + ((f3 * rpm) * rpm + f5 * rpm);

    if (gearRatio == 1.0f) {
        f3 = *(f32 *)(transData + 0x14);
    } else {
        f2 = f2 * gearRatio;
        f3 = *(f32 *)(transData + 0x14) / gearRatio;
        f1 = f1 * gearRatio;
    }

    f6 = *(f32 *)(car + 0x9e0);
    if (f6 > 0.0f) {
        f4 = 0x1.56057c0000000p+5f /* 0x422B02BE (orig; decimal 42.75268 rounds elsewhere) */ * f6;
        f5 = 0.20000005f * f6;
        f2 = f2 + f4;
        f4 = 1.0f + f5;
        f1 = f1 * f4;
    } else if ((*(u32 *)(car + 0x9f4) & 0x2000) != 0) {
        f2 = f2 + 0x1.56057c0000000p+4f /* 0x41AB02BE (orig; decimal 21.37634 rounds elsewhere) */;
        f1 = f1 * 1.1f;
    }

    f5 = *(f32 *)(car + 0x9e8);
    if (f5 > 1.0f) {
        f5 = f5 - 1.0f;
        f4 = 11.400715f * f5;
        f2 = f2 + f4;
        f4 = 1.0f + 0.20000005f * f5;
        f1 = f1 * f4;
    } else if (f5 < 1.0f) {
        f6 = f5 - 1.0f;
        f5 = 1.0f - f5;
        f4 = 11.400715f * f6;
        f2 = f2 + f4;
        f4 = 1.0f + -0.19999999f * f5;
        f1 = f1 * f4;
    }

    if ((*(u32 *)(car + 0x9f4) & 0x40) != 0) {
        f2 = f2 - 22.80143f;
        f1 = f1 * 0.7f;
    }

    f5 = *(f32 *)(trans + 0xfc);
    if (f5 == 0.0f) {
        if ((*(u8 *)(car + 0x34) & 6) != 0) {
            f1 = f1 * 2.0f;
        }
        f1 = f1 * rpm;
    } else {
        f1 = f1 * rpm;
    }

    f32 f0 = *(f32 *)(trans + 0xfc);
    *(f32 *)(trans + 0x104) = f2 * f0;
    f0 = *(f32 *)(trans + 0x104) - (f1) + *(f32 *)(trans + 0x108);
    *(f32 *)(trans + 0x10c) = f0;

    f1 = f0 * dt;
    f3 = f3 * f1;
    rpm = *(f32 *)(trans + 0xcc) + f3;
    *(f32 *)(trans + 0xcc) = rpm;

    transData = *(u8 **)(trans + 8);
    if (rpm <= *(f32 *)(transData + 8)) {
        *(f32 *)(trans + 0xcc) = *(f32 *)(transData + 8);
        if (*(f32 *)(*(u8 **)(car + 0xc) + 0x154) < 0.625f) {
            *(s8 *)(trans + 0xdc) = -1;
        }
    } else if (rpm > *(f32 *)(transData + 4)) {
        *(f32 *)(trans + 0xcc) = *(f32 *)(transData + 4);
    }

    if (*(f32 *)(car + 0x9f8) > 0.0f) {
        *(f32 *)(car + 0x9f8) = *(f32 *)(car + 0x9f8) - dt;
    }

    *(u32 *)(car + 0x9f4) &= ~0x4000;

    if ((*(u32 *)(car + 0x9f4) & 0x20) == 0) {
        f0 = 2.0f;
    } else {
        f0 = 1.0f;
    }

    if (f3 < 0.0f && *(f32 *)(trans + 0xfc) == 0.0f) {
        *(u32 *)(car + 0x9f8) = 0;
    }

    gear = *(s8 *)(trans + 0xdc);
    if (gear > 0 && *(f32 *)(car + 0x9f8) <= 0.0f) {
        if (f3 <= -0.001f) {
            if (gear >= 2) {
                u8 *tData = *(u8 **)(trans + 8);
                f2 = (*(f32 *)(tData + gear * 4 + 0x1c) + (*(f32 *)(car + 0x9e4) - *(f32 *)(tData + 0x30))) * 0.9f;
                if (*(u8 *)(car + 0x6b0) != 0) {
                    f4 = f2 - 0.7509328f;
                    if (*(f32 *)(trans + 0xcc) < *(f32 *)(tData + 0x10) ||
                        f4 * 0.9f > *(f32 *)(*(u8 **)(car + 0xc) + 0x78)) {
                        *(f32 *)(car + 0x9f8) = 0.2f;
                        gear = *(s8 *)(trans + 0xdc) - 1;
                        *(s8 *)(trans + 0xdc) = gear;
                        *(f32 *)(trans + 0xcc) = *(f32 *)(trans + gear * 4 + 0xe4) *
                            (((*(f32 *)(*(u8 **)(car + 0xc) + 0x78) / *(f32 *)(car + 0x1b8)) * 60.0f) / 6.2831855f);
                    }
                }
            }
        } else if (gear < 4) {
            u8 *tData = *(u8 **)(trans + 8);
            if (*(f32 *)(trans + 0xcc) > *(f32 *)(tData + 0xc)) {
                f5 = (*(f32 *)(trans + 0xf8) + (*(f32 *)(car + 0x9e4) - *(f32 *)(tData + 0x30))) * 0.9f;
                if ((f5 - 0.52565295f) * 0.9f < *(f32 *)(*(u8 **)(car + 0xc) + 0x78)) {
                    mode = *(s32 *)(car + 0x2b8);
                    if (mode == 0 || mode == 1 || mode == 2) {
                        f2 = 20.0f;
                    } else {
                        mode = *(s32 *)(car + 0x2bc);
                        if (mode == 0 || mode == 1 || mode == 2) {
                            f2 = 20.0f;
                        } else {
                            f2 = 200.0f;
                        }
                    }
                    if (*(f32 *)(trans + 0x118) < f2) {
                        *(f32 *)(car + 0x9f8) = f0;
                        gear = *(s8 *)(trans + 0xdc) + 1;
                        *(s8 *)(trans + 0xdc) = gear;
                        *(f32 *)(trans + 0xcc) = *(f32 *)(trans + gear * 4 + 0xe4) *
                            (((*(f32 *)(*(u8 **)(car + 0xc) + 0x78) / *(f32 *)(car + 0x1b8)) * 60.0f) / 6.2831855f);
                    }
                }
            }
        }
    }

    if (*(f32 *)(trans + 0xfc) > 0.0f) {
        if (*(f32 *)(car + 0x9f8) > f0 * 0.95f) {
            *(u32 *)(car + 0x9f4) |= 0x4000;
        }
    }

    *(f32 *)(trans + 0x100) = (*(f32 *)(trans + 0xcc) * 6.2831855f) / 60.0f;

    gear = *(s8 *)(trans + 0xdc);
    if (gear < 0) {
        *(u32 *)(trans + 0xf8) = 0x417c503c;
        *(u32 *)(trans + 0xe0) = 0;
    } else {
        *(f32 *)(trans + 0xe0) = *(f32 *)(trans + gear * 4 + 0xe4);
        f2 = *(f32 *)(car + 0x9e4);
        if (*(f32 *)(car + 0x9dc) > 0.0f) {
            f2 += *(f32 *)(car + 0x9dc) * 0.7509328f;
        }
        if (*(f32 *)(car + 0x9e0) > 0.0f) {
            f2 += *(f32 *)(car + 0x9e0) * 1.2765857f;
        }
        if ((*(u32 *)(car + 0x9f4) & 0x2000) != 0) {
            f2 += 0.15018655f;
        }
        if ((*(u32 *)(car + 0x9f4) & 0x40) != 0) {
            f2 -= 2.2527983f;
        }
        *(f32 *)(trans + 0xe0) = *(f32 *)(trans + 0xe0) * (*(f32 *)(*(u8 **)(car + 0x7c) + 0x30) / f2);
        gear = *(s8 *)(trans + 0xdc);
        if (gear == 4) {
            *(f32 *)(trans + 0xf8) = f2;
        } else {
            *(f32 *)(trans + 0xf8) = *(f32 *)(*(u8 **)(trans + 8) + gear * 4 + 0x20);
        }
    }

    f1 = *(f32 *)(trans + 0xd0);
    f2 = f1 + (*(f32 *)(trans + 0xcc) - f1) * 0.5f;
    *(f32 *)(trans + 0xd0) = f2;

    f1 = *(f32 *)(trans + 0xd8);
    *(f32 *)(trans + 0xd8) = f1 + (f2 * *(f32 *)(trans + 0xd4) - f1) * 0.5f;

    return *(f32 *)(trans + 0x104);
}
