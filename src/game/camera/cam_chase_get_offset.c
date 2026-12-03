/* @orig func_0015AB10 0x0015AB10 */
#include "ps2types.h"

/*
 * func_0015AB10
 *
 * Reads vector/dimensions from an object struct, modifies them based on
 * vehicle/game configuration flags and table lookup (handling adjustments
 * depending on mode/difficulty), and computes the 2D hypotenuse/magnitude:
 * obj->magnitude = sqrt(obj->x * obj->x + obj->y * obj->y).
 */

extern u8 D_000005B4[];
extern u8 D_00000A82[];
extern s32 D_00000AE0;

extern f32 sqrtf(f32);

void cam_chase_get_offset(u8 *obj, f32 *outX, f32 *outY, f32 *outZ) {
    s32 index = *(s32 *)(obj + 0x40);
    u8 *entry = *(u8 **)&D_000005B4[index * 20];
    f32 x = *(f32 *)(obj + 0xa4);
    f32 y = *(f32 *)(obj + 0xa8);
    f32 z = *(f32 *)(obj + 0xac);

    *outX = x;
    *outY = y;
    *outZ = z;

    if (*(u32 *)(entry + 0x1c) & 0x01000000) {
        u8 *sub = *(u8 **)(entry + 0xa08);
        u8 mode = D_00000A82[sub[0x137] * 8];

        switch (mode) {
        case 0x1d:
        case 0x08:
            if (D_00000AE0 < 2) {
                *outY = *outY + 0.046875f;
                *outZ = *outZ + 0.03125f;
            } else {
                *outY = *outY + 0.09375f;
                *outZ = *outZ + 0.046875f;
            }
            break;

        case 0x1b:
        case 0x09:
            if (D_00000AE0 < 2) {
                *outY = *outY + 0.0625f;
                *outZ = *outZ + 0.0625f;
            } else {
                *outY = *outY + 0.109375f;
                *outZ = *outZ + 0.0625f;
            }
            break;

        case 0x21:
            if (D_00000AE0 < 2) {
                *outZ = *outZ + 0.03125f;
            } else {
                *outY = *outY + 0.046875f;
                *outZ = *outZ + 0.03125f;
            }
            break;

        case 0x1f:
            *outX = *outX - 0.3125f;
            *outY = *outY + 0.15625f;
            *outZ = *outZ + 0.03125f;
            break;

        case 0x20:
            *outX = *outX - 0.3125f;
            *outY = *outY + 0.40625f;
            *outZ = *outZ + 0.09375f;
            break;

        default:
            break;
        }
    }

    {
        f32 fx = *outX;
        f32 fy = *outY;
        *(f32 *)(obj + 0xa0) = __builtin_sqrtf(fy * fy + fx * fx);
    }
}
