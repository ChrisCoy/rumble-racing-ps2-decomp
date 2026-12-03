#include "ps2types.h"

typedef void (*CarBodyCb)(u8 *, u8 *);

/*
 * car_update_wheel_transforms (@orig func_00139910)
 *
 * Transforms the car's 4 wheel-mount world positions (+0x3C0) from the rigid
 * body matrix (body+0xA0) and local offsets (mesh+0x50), caches scaled front/
 * rear/left/right suspension vectors (+0x790..0x7C0), and runs the body hook.
 */
void car_update_wheel_transforms(u8 *car)
{
    u8 *mesh = *(u8 **)(car + 0x14);
    u8 *body = *(u8 **)(car + 0x0c);
    u8 *body_sub;
    CarBodyCb cb;
    f32 s;
    const f32 *src;
    f32 *dst;

    ps2_vmul_mat4x4((f32 *)(car + 0x3c0), (const f32 *)(body + 0xa0), (const f32 *)(mesh + 0x50));

    body = *(u8 **)(car + 0x0c);
    s = *(f32 *)(mesh + 0x58);
    src = (const f32 *)(body + 0xc0);
    dst = (f32 *)(car + 0x790);
    dst[0] = src[0] * s; dst[1] = src[1] * s; dst[2] = src[2] * s; dst[3] = src[3] * s;

    body = *(u8 **)(car + 0x0c);
    s = *(f32 *)(mesh + 0x78);
    src = (const f32 *)(body + 0xc0);
    dst = (f32 *)(car + 0x7a0);
    dst[0] = src[0] * s; dst[1] = src[1] * s; dst[2] = src[2] * s; dst[3] = src[3] * s;

    body = *(u8 **)(car + 0x0c);
    s = *(f32 *)(mesh + 0x50);
    src = (const f32 *)(body + 0xa0);
    dst = (f32 *)(car + 0x7b0);
    dst[0] = src[0] * s; dst[1] = src[1] * s; dst[2] = src[2] * s; dst[3] = src[3] * s;

    body = *(u8 **)(car + 0x0c);
    s = *(f32 *)(mesh + 0x60);
    src = (const f32 *)(body + 0xa0);
    dst = (f32 *)(car + 0x7c0);
    dst[0] = src[0] * s; dst[1] = src[1] * s; dst[2] = src[2] * s; dst[3] = src[3] * s;

    body_sub = *(u8 **)(car + 0x10);
    cb = *(CarBodyCb *)(body_sub + 8);
    if (cb != NULL) {
        cb(body_sub, *(u8 **)(car + 0x0c) + 0xa0);
    }
}
