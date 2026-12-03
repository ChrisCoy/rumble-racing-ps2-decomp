/* @orig func_0017CA40 0x0017CA40 */
#include "ps2types.h"

/*
 * func_0017CA40: Updates angular motion / orientation / state variables based on input
 * float param_1 ($f12) and object pointer param_2 ($a0).
 * Handles angle wrapping to [-pi, pi] and vector coprocessor 2 (VU0) operations.
 */
void ai_vehicle_integrate_angles(float fDelta, u8 *pObj) {
    u32 flags;
    u8 *pV;
    f32 baseVal;
    f32 scale;
    f32 fVal;
    f32 angle;

    flags = *(u32 *)(pObj + 0x154);
    if (((flags >> 28) & 3) == 0) {
        return;
    }

    pV = pObj + 0xf0;

    if (*(f32 *)(pV + 0x8c) != 0.0f) {
        f32 diff;
        baseVal = *(f32 *)(pV + 0x30);
        diff = baseVal - __builtin_fabsf(fDelta);
        *(f32 *)(pV + 0x90) = 2.0f * (*(f32 *)(pV + 0x8c) * (*(f32 *)(pV + 0x34) * diff));
    }

    baseVal = *(f32 *)(pV + 0x30);
    fVal = *(f32 *)(pV + 0x3c);
    if (fVal != 0.0f && (*(u32 *)(pV + 0x64) & 0x800) == 0) {
        scale = 0.5f * fVal * *(f32 *)(pV + 0x34);
        angle = *(f32 *)(pV + 0x74) + scale * (baseVal + fDelta);
        *(f32 *)(pV + 0x78) = angle;
        if (*(f32 *)(pV + 0x78) > 3.1415927f) {
            *(f32 *)(pV + 0x78) -= 6.2831855f;
        }
        if (*(f32 *)(pV + 0x78) < -3.1415927f) {
            *(f32 *)(pV + 0x78) += 6.2831855f;
        }
    }

    fVal = *(f32 *)(pV + 0x40);
    if (fVal != 0.0f) {
        scale = 0.5f * (baseVal + fDelta) * *(f32 *)(pV + 0x34);
        angle = *(f32 *)(pV + 0x80) + fVal * scale;
        *(f32 *)(pV + 0x84) = angle;
        if (*(f32 *)(pV + 0x84) > 3.1415927f) {
            *(f32 *)(pV + 0x84) -= 6.2831855f;
        }
        if (*(f32 *)(pV + 0x84) < -3.1415927f) {
            *(f32 *)(pV + 0x84) += 6.2831855f;
        }
    }

    {
        f32 factor = *(f32 *)(pV + 0x34) * (baseVal - __builtin_fabsf(fDelta));
        f32 factorSq = factor * factor;

        /*
         * Original VU0 macro sequence (0017CC34..0017CC50):
         *   lqc2 vf9, 0x40(obj); lqc2 vf10, 0x100(obj); qmtc2 factorSq, vf11
         *   vmove.w vf12, vf9; vaddax.xyz ACC, vf9, vf0x; vmaddx.xyz vf12, vf10, vf11x
         *   sqc2 vf12, 0x40(obj)
         * i.e. pos.xyz += vel.xyz * factorSq, with .w kept unchanged.
         */
        f32 *pos = (f32 *)(pObj + 0x40);
        f32 *vel = (f32 *)(pObj + 0x100);
        pos[0] = pos[0] + vel[0] * factorSq;
        pos[1] = pos[1] + vel[1] * factorSq;
        pos[2] = pos[2] + vel[2] * factorSq;
    }
}
