/* @orig func_00136F30 0x00136F30 */
#include "ps2types.h"

/*
 * func_00136F30 - Engine/transmission/RPM dynamics simulation update.
 * Calculates engine torque, RPM updates based on throttle, load, gear ratios,
 * and drivetrain resistance, updating vehicle powertrain state.
 *
 * Parameters:
 *   a0: Car physics / vehicle structure pointer
 *   a1: Engine / transmission subsystem structure pointer
 *   f12: Delta time (f32)
 */
f32 car_engine_step_torque_rpm(void *car, void *engine, f32 dt)
{
    u8 *car_ptr = (u8 *)car;
    u8 *eng_ptr = (u8 *)engine;

    f32 rpm = *(f32 *)(eng_ptr + 0xcc);
    s32 rpm_bucket = (s32)(rpm / 1000.0f);
    u8 *bucket_ptr = eng_ptr + rpm_bucket * 12;

    u8 *info_ptr = *(u8 **)(eng_ptr + 8);
    f32 curve_mult = *(f32 *)(eng_ptr + 4);
    f32 drag = *(f32 *)(info_ptr + 0x18);
    f32 c = *(f32 *)(bucket_ptr + 0x0c);
    f32 b = *(f32 *)(bucket_ptr + 0x10);
    f32 a = *(f32 *)(bucket_ptr + 0x14);

    /* Quadratic torque curve evaluation: orig uses mul.s + mula.s + madd.s + add.s:
     * t = c * rpm; ACC = rpm * t; f2 = ACC + b * rpm; torque = a + f2. */
    f32 t = c * rpm;
    f32 torque = a + ((rpm * t) + (b * rpm));
    f32 inv_inertia;

    if (curve_mult == 1.0f) {
        inv_inertia = *(f32 *)(info_ptr + 0x14);
    } else {
        torque *= curve_mult;
        inv_inertia = *(f32 *)(info_ptr + 0x14) / curve_mult;
        drag *= curve_mult;
    }

    /* Adjustments based on car tuning/upgrades */
    f32 tune_boost = *(f32 *)(car_ptr + 0x9e0);
    if (tune_boost > 0.0f) {
        torque += tune_boost * 42.752678f;  /* 0x422b02be */
        drag *= (tune_boost * 0.20000005f + 1.0f); /* 0x3e4ccccd */
    } else if (*(u32 *)(car_ptr + 0x9f4) & 0x2000) {
        torque += 21.376339f;               /* 0x41ab02be */
        drag *= 1.1f;                       /* 0x3f8ccccd */
    }

    f32 tune_factor = *(f32 *)(car_ptr + 0x9e8);
    if (tune_factor > 1.0f) {
        f32 diff = tune_factor - 1.0f;
        torque += diff * 11.400715f;        /* 0x41366954 */
        drag *= (diff * 0.20000005f + 1.0f);
    } else if (tune_factor < 1.0f) {
        f32 diff = tune_factor - 1.0f;
        torque += diff * 11.400715f;        /* 0x41366954 */
        drag *= ((1.0f - tune_factor) * -0x1.999998p-3f /* 0xBE4CCCCC exactly (orig) */ + 1.0f); /* 0xbe4ccccc */
    }

    if (*(u32 *)(car_ptr + 0x9f4) & 0x40) {
        torque -= 22.80143f;                /* 0x41b66954 */
        drag *= 0.7f;                       /* 0x3f333333 */
    }

    /* Idle / off-throttle resistance */
    f32 throttle = *(f32 *)(eng_ptr + 0xfc);
    if (throttle == 0.0f) {
        if (*(u8 *)(car_ptr + 0x34) & 6) {
            drag *= 2.0f;
        }
    }

    torque *= throttle;
    *(f32 *)(eng_ptr + 0x104) = torque;

    f32 net_torque = torque - (drag * rpm);
    *(f32 *)(eng_ptr + 0x10c) = net_torque;

    /* Integrate RPM: orig computes (net_torque * dt) first, then * inv_inertia */
    rpm += inv_inertia * (net_torque * dt);
    *(f32 *)(eng_ptr + 0xcc) = rpm;

    /* RPM limits clamping */
    f32 max_rpm = *(f32 *)(info_ptr + 8);
    if (rpm <= max_rpm) {
        rpm = max_rpm;
        *(f32 *)(eng_ptr + 0xcc) = rpm;

        u8 *sub_system = *(u8 **)(car_ptr + 0x0c);
        if (*(f32 *)(sub_system + 0x154) < 0.625f) { /* 0x3f200000 */
            *(s8 *)(eng_ptr + 0xdc) = -1;
        }
    } else {
        f32 min_rpm = *(f32 *)(info_ptr + 4);
        if (rpm > min_rpm) {
            rpm = min_rpm;
            *(f32 *)(eng_ptr + 0xcc) = rpm;
        }
    }

    /* Compute angular velocity: rad/s = rpm * 2pi / 60 */
    *(f32 *)(eng_ptr + 0x100) = (rpm * 6.2831855f) / 60.0f; /* 0x40c90fdb, 0x42700000 */

    s8 gear = *(s8 *)(eng_ptr + 0xdc);
    if (gear < 0) {
        *(u32 *)(eng_ptr + 0xf8) = 0x417c503c; /* 15.77f */
        *(f32 *)(eng_ptr + 0xe0) = 0.0f;
    } else {
        *(f32 *)(eng_ptr + 0xe0) = *(f32 *)(eng_ptr + 0xe4 + gear * 4);

        f32 gear_ratio = *(f32 *)(car_ptr + 0x9e4);
        f32 mod1 = *(f32 *)(car_ptr + 0x9dc);
        if (mod1 > 0.0f) {
            gear_ratio += mod1 * 0.7509328f; /* 0x3f403d22 */
        }

        f32 mod2 = *(f32 *)(car_ptr + 0x9e0);
        if (mod2 > 0.0f) {
            gear_ratio += mod2 * 1.2765857f; /* 0x3fa36729 */
        }

        if (*(u32 *)(car_ptr + 0x9f4) & 0x2000) {
            gear_ratio += 0.15018655f;       /* 0x3e19ca81 */
        }

        if (*(u32 *)(car_ptr + 0x9f4) & 0x40) {
            gear_ratio -= 2.2527983f;        /* 0x40102dd9 */
        }

        u8 *diff_ptr = *(u8 **)(car_ptr + 0x7c);
        *(f32 *)(eng_ptr + 0xe0) *= (*(f32 *)(diff_ptr + 0x30) / gear_ratio);

        if (gear == 4) {
            *(f32 *)(eng_ptr + 0xf8) = gear_ratio;
        } else {
            *(f32 *)(eng_ptr + 0xf8) = *(f32 *)(info_ptr + 0x20 + gear * 4);
        }
    }

    /* Smoothed RPM and smoothed load filtering */
    f32 smoothed_rpm = *(f32 *)(eng_ptr + 0xd0) + (rpm - *(f32 *)(eng_ptr + 0xd0)) * 0.5f;
    *(f32 *)(eng_ptr + 0xd0) = smoothed_rpm;

    f32 target_load = smoothed_rpm * *(f32 *)(eng_ptr + 0xd4);
    f32 smoothed_load = *(f32 *)(eng_ptr + 0xd8) + (target_load - *(f32 *)(eng_ptr + 0xd8)) * 0.5f;
    *(f32 *)(eng_ptr + 0xd8) = smoothed_load;

    /* Output drive force / wheel torque */
    if (gear < 0) {
        return 0.0f;
    }

    if (*(f32 *)(eng_ptr + 0xe0) > 0.0f) {
        return *(f32 *)(eng_ptr + 0x104) * 93.75f; /* 0x42bb8000 */
    } else {
        return -*(f32 *)(eng_ptr + 0x104) * 93.75f;
    }
}
