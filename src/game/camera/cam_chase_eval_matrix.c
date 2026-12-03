/* @orig func_0015B9F0 0x0015B9F0 */
#include "ps2types.h"

extern u8 D_001F1CA8[];
extern void cam_chase_get_offset(u8 *obj, f32 *outX, f32 *outY, f32 *outZ);
extern void camera_build_lookat_basis(const f32 *a0, const f32 *a1, f32 *mat);

s32 cam_chase_eval_matrix(u8 *obj, u32 unused, f32 *outMat)
{
    s32 slot;
    u8 *rec;
    f32 *pos;
    const f32 *v0;
    const f32 *v1;
    const f32 *v3;
    f32 target[4];
    f32 s0, s1;
    (void)unused;

    if (*(u32 *)obj == 0u) {
        return 0;
    }
    slot = *(s32 *)(obj + 0x40);
    if (*(u8 **)(D_001F1CA8 + slot * 20) == NULL) {
        return 0;
    }
    cam_chase_get_offset(obj, (f32 *)(obj + 0xb0), (f32 *)(obj + 0xb4), (f32 *)(obj + 0xb8));

    slot = *(s32 *)(obj + 0x40);
    rec = *(u8 **)(D_001F1CA8 + slot * 20);
    v0 = (const f32 *)(rec + ((u32)*(u16 *)(obj + 0xc4) << 4));
    s0 = *(f32 *)(obj + 0xb0);
    pos = outMat + 12;
    pos[0] = v0[0] * s0;
    pos[1] = v0[1] * s0;
    pos[2] = v0[2] * s0;
    pos[3] = v0[3] * s0;

    slot = *(s32 *)(obj + 0x40);
    rec = *(u8 **)(D_001F1CA8 + slot * 20);
    v1 = (const f32 *)(rec + 0x10);
    s1 = *(f32 *)(obj + 0xb4);
    pos[0] = (v1[0] * s1) + pos[0];
    pos[1] = (v1[1] * s1) + pos[1];
    pos[2] = (v1[2] * s1) + pos[2];
    pos[3] = (v1[3] * s1) + pos[3];

    slot = *(s32 *)(obj + 0x40);
    rec = *(u8 **)(D_001F1CA8 + slot * 20);
    v3 = (const f32 *)(rec + 0x30);
    pos[0] = pos[0] + v3[0];
    pos[1] = pos[1] + v3[1];
    pos[2] = pos[2] + v3[2];
    pos[3] = 1.0f;

    slot = *(s32 *)(obj + 0x40);
    rec = *(u8 **)(D_001F1CA8 + slot * 20);
    v3 = (const f32 *)(rec + 0x30);
    target[0] = v3[0];
    target[1] = v3[1] + *(f32 *)(obj + 0xb8);
    target[2] = v3[2];
    target[3] = v3[3];

    camera_build_lookat_basis(pos, target, outMat);
    return 1;
}
