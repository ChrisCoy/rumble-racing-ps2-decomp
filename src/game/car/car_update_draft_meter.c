/* @orig func_00174980 0x00174980 */
#include "ps2types.h"

extern f32 math_calc_heading_diff(f32 heading, f32 *posA, f32 *posB, f32 *outLen); /* func_001747B0 */

// Updates vehicle/target tracking or assist meter based on position, angles, and speed checks
void car_update_draft_meter(f32 dist, u8 *objA, u8 *objB, s32 deltaTime)
{
    f32 currentVal;
    f32 newVal;
    f32 diffAngle;
    u8 *extraA;
    u8 *extraB;

    currentVal = *(f32 *)(*(u8 **)(objA + 0xEC) + 0x9DC);

    if (objB == NULL) {
        goto failure;
    }

    if (objA[0xC6] == 7 && objB[0xC6] == 7) {
        extraA = *(u8 **)(objA + 0x158);
        extraB = *(u8 **)(objB + 0x158);
        if (extraB[0x3D] >= extraA[0x3D]) {
            goto failure;
        }
    }

    if (dist > 9.375f || dist <= 0.0625f) {
        goto failure;
    }

    if (*(f32 *)(objA + 0xD8) < *(f32 *)(objA + 0x118) * 0.75f) {
        goto failure;
    }

    diffAngle = *(f32 *)(objA + 0x11C) - *(f32 *)(objB + 0x11C);
    if (__builtin_fabsf(diffAngle) > 0.392699093f) {
        goto failure;
    }

    diffAngle = math_calc_heading_diff(*(f32 *)(objA + 0x11C), (f32 *)(objB + 0x40), (f32 *)(objA + 0x40), NULL);
    if (__builtin_fabsf(diffAngle) > 0.392699093f) {
        goto failure;
    }

    if (objA[0xC6] == 7 && objB[0xC6] == 7) {
        if (*(f32 *)(objA + 0x118) < *(f32 *)(objB + 0x118)) {
            goto failure;
        }
    }

    newVal = currentVal + (((f32)deltaTime * ((((9.375f - dist) + 0.625f) * 0.5f) / 9.375f)) / 1200.0f);
    if (newVal <= 1.0f) {
        currentVal = newVal;
    } else {
        currentVal = 1.0f;
    }
    goto update;

failure:
    if (currentVal > 0.0f) {
        currentVal -= ((f32)deltaTime * 0.7f) / 1200.0f;
        if (currentVal < 0.0f) {
            currentVal = 0.0f;
        }
    }

update:
    if (currentVal != *(f32 *)(*(u8 **)(objA + 0xEC) + 0x9DC)) {
        *(f32 *)(*(u8 **)(objA + 0xEC) + 0x9DC) = currentVal;
        if (objA[0xC6] == 7 && currentVal > 0.0f) {
            extraA = *(u8 **)(objA + 0x158);
            *(u32 *)(extraA + 0x14) |= 0x1000;
        }
    }
}
