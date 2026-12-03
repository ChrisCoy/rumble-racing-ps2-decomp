/* @orig func_0014C510 0x0014C510 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void memcpy(void *dst, const void *src, u32 size);
extern void *heap_alloc(s32 arg0, s32 arg1, u32 size);

/*
 * func_0014C510
 *
 * Initializes an object structure from a template/parameter block.
 * Copies 0x60 bytes of data, calculates bounding dimension extents and radius,
 * determines primary orientation axis (0, 1, or 2) based on largest dimension,
 * zeroes out internal vectors/states, allocates buffer if needed, and copies
 * float parameters.
 */
s32 phys_collider_base_init(u8 *obj, const u8 *src) {
    f32 diffX1, diffX2, maxX;
    f32 diffY1, diffY2, maxY;
    f32 diffZ1, diffZ2, maxZ;
    f32 rad;
    f32 dimX, dimY, dimZ;
    s32 axis;
    void *buf;
    u32 i;

    /* Copy 0x60 bytes from src + 0x10 to obj + 0x10 */
    memcpy(obj + 0x10, src + 0x10, 0x60);

    /* Compute maximum X extent from center (0x10) */
    diffX1 = *(f32 *)(obj + 0x24) - *(f32 *)(obj + 0x10);
    if (diffX1 < 0.0f) diffX1 = -diffX1;

    diffX2 = *(f32 *)(obj + 0x20) - *(f32 *)(obj + 0x10);
    if (diffX2 < 0.0f) diffX2 = -diffX2;

    maxX = (diffX1 <= diffX2) ? diffX2 : diffX1;

    /* Compute maximum Y extent from center (0x14) */
    diffY1 = *(f32 *)(obj + 0x2c) - *(f32 *)(obj + 0x14);
    if (diffY1 < 0.0f) diffY1 = -diffY1;

    diffY2 = *(f32 *)(obj + 0x28) - *(f32 *)(obj + 0x14);
    if (diffY2 < 0.0f) diffY2 = -diffY2;

    maxY = (diffY1 <= diffY2) ? diffY2 : diffY1;

    /* Compute maximum Z extent from center (0x18) */
    diffZ1 = *(f32 *)(obj + 0x34) - *(f32 *)(obj + 0x18);
    if (diffZ1 < 0.0f) diffZ1 = -diffZ1;

    diffZ2 = *(f32 *)(obj + 0x30) - *(f32 *)(obj + 0x18);
    if (diffZ2 < 0.0f) diffZ2 = -diffZ2;

    maxZ = (diffZ1 <= diffZ2) ? diffZ2 : diffZ1;

    /* Calculate radius and radius squared */
    rad = __builtin_sqrtf(maxX * maxX + maxY * maxY + maxZ * maxZ);
    *(f32 *)(obj + 0x1a8) = rad;
    *(f32 *)(obj + 0x1ac) = rad * rad;

    /* Determine dominant axis */
    dimX = *(f32 *)(obj + 0x38);
    dimY = *(f32 *)(obj + 0x3c);
    dimZ = *(f32 *)(obj + 0x40);

    if (dimX <= dimY) {
        if (dimY <= dimZ) {
            axis = 2;
        } else {
            axis = 1;
        }
    } else {
        if (dimX <= dimZ) {
            axis = 2;
        } else {
            axis = 0;
        }
    }
    *(s32 *)(obj + 0x60) = axis;

    /* Set half-extent along dominant axis and clear other components */
    if (axis == 2) {
        *(u32 *)(obj + 0x50) = 0;
        *(u32 *)(obj + 0x54) = 0;
        *(f32 *)(obj + 0x58) = *(f32 *)(obj + 0x40) / 2.0f;
        *(u32 *)(obj + 0x5c) = 0;
    } else if (axis == 1) {
        *(u32 *)(obj + 0x50) = 0;
        *(f32 *)(obj + 0x54) = *(f32 *)(obj + 0x3c) / 2.0f;
        *(u32 *)(obj + 0x58) = 0;
        *(u32 *)(obj + 0x5c) = 0;
    } else {
        *(f32 *)(obj + 0x50) = *(f32 *)(obj + 0x38) / 2.0f;
        *(u32 *)(obj + 0x54) = 0;
        *(u32 *)(obj + 0x58) = 0;
        *(u32 *)(obj + 0x5c) = 0;
    }

    /* Clear vector/state fields at 0x80..0xAF and 0xD0..0xFF */
    *(u128 *)(obj + 0x80) = (u128){0, 0};
    *(u128 *)(obj + 0x90) = (u128){0, 0};
    *(u16 *)(obj + 0xa0) = 0;
    *(u8 *)(obj + 0xa2) = 0;
    *(u32 *)(obj + 0xa4) = 0;
    *(u32 *)(obj + 0xac) = 0;

    *(u128 *)(obj + 0xd0) = (u128){0, 0};
    *(u128 *)(obj + 0xe0) = (u128){0, 0};
    *(u16 *)(obj + 0xf0) = 0;
    *(u8 *)(obj + 0xf2) = 0;
    *(u32 *)(obj + 0xf4) = 0;
    *(u32 *)(obj + 0xfc) = 0;

    /* Copy or allocate buffer */
    *(u32 *)(obj + 0x1a0) = *(u32 *)(src + 0x70);

    buf = *(void **)src;
    if (buf == NULL) {
        buf = heap_alloc(4, 2, 0x40);
        if (buf == NULL) {
            return 0;
        }
        *(u32 *)(obj + 0x1a0) |= 0x80000000;
    }

    *(void **)(obj + 0xc) = buf;
    *(u32 *)buf = 0;

    /* Copy 10 float parameters from src + 0x74 to obj + 0x1b0 */
    for (i = 0; i < 10; i++) {
        *(f32 *)(obj + 0x1b0 + i * 4) = *(f32 *)(src + 0x74 + i * 4);
    }

    /* Clear trailing flags and state */
    *(u32 *)(obj + 0x1e0) = 0;
    *(u8 *)(obj + 0x1e5) = 0;
    *(u32 *)(obj + 0x70) = 0;
    *(u32 *)(obj + 0x74) = 0;

    return 1;
}
