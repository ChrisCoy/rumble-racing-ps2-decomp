/* @orig func_001480A0 0x001480A0 */
#include "ps2types.h"

extern f32 D_001EA740[];

/*
 * func_001480A0
 *
 * Adjusts a target float parameter (e.g., suspension or height offset) based on
 * state flags, timing/delta, and limits, updating related vehicle/wheel state offsets.
 */
void phys_update_surface_height(f32 delta, f32 rate, u8 *objA, u8 *objB, f32 *outVal, s32 flag) {
    u32 index;
    f32 target;

    if (delta > 0.0f) {
        *outVal = *(f32 *)(objB + 0x78) + delta;
        index = 0;
    } else {
        u8 **pPtr = *(u8 ***)(objB + 0x0c);
        if (*pPtr == NULL) {
            index = 1;
        } else {
            index = (*(u16 *)(*pPtr + 0x0e) >> 7) & 0x0f;
        }

        target = *(f32 *)(objB + 0x78) + D_001EA740[index];
        if (target >= *outVal) {
            *outVal = target;
        } else if (target < *outVal) {
            if (flag == 0) {
                *outVal = target;
            } else {
                f32 step;
                if (index < 8) {
                    step = 2.1875f;
                } else {
                    step = 4.375f;
                    if (*(f32 *)(objA + 0x64) > 0.625f) {
                        step = 21.875f;
                    }
                }
                f32 newVal = *outVal - step * rate;
                if (newVal < target) {
                    newVal = target;
                }
                *outVal = newVal;
            }
        }
    }

    if (flag != 0) {
        if (index < 2 || (*(u32 *)(objB + 0x1a0) & 0x40) != 0 || *(u8 *)(objB + 0x1e4) != 0) {
            f32 limit = *(f32 *)(objA + 0xd4) + *(f32 *)(objB + 0x1a8);
            if (limit > *outVal * 0.75f && *(f32 *)(objA + 0x64) > 0.0f) {
                if (limit > *outVal) {
                    *(f32 *)(objA + 0x64) = 0.0f;
                    *(f32 *)(objA + 0xd4) = *outVal - *(f32 *)(objB + 0x1a8);
                } else {
                    *(f32 *)(objA + 0x64) *= 0.96f;
                }
                if (*(f32 *)(objA + 0x64) < 0.03125f) {
                    *(f32 *)(objA + 0x64) = 0.0f;
                }
            }
        } else {
            if (*(f32 *)(objA + 0xd4) > *outVal - *(f32 *)(objB + 0x1a8)) {
                f32 maxDiff = 0.0f;
                s32 i = 0;
                u8 *rowPtr = objB;
                do {
                    s32 j = 0;
                    u8 *elemPtr = rowPtr;
                    do {
                        f32 diff = *(f32 *)(elemPtr + 0x294) - *outVal;
                        if (diff > maxDiff) {
                            maxDiff = diff;
                        }
                        j++;
                        elemPtr += 0x10;
                    } while (j < 4);
                    i++;
                    rowPtr += 0x40;
                } while (i < 2);

                if (maxDiff > 0.0f) {
                    *(f32 *)(objA + 0xd4) -= maxDiff;
                    if (*(f32 *)(objA + 0x64) > 0.0f) {
                        *(f32 *)(objA + 0x64) *= -0.1f;
                    }
                }
            }
        }
    }
}
