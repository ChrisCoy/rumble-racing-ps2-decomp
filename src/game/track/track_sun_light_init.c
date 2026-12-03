/* @orig func_00160860 0x00160860 */
#include "ps2types.h"

extern u8 D_001EABA0[];
extern u8 D_001F2390[];
extern u8 *D_001ED120;
extern u8 *D_001ED9F4;

void track_sun_light_init(u8 *obj)
{
    const f32 *src20 = (const f32 *)(obj + 0x20);
    f32 *dst10 = (f32 *)(obj + 0x10);
    f32 inv = ps2_rsqrtf_rz((src20[0] * src20[0] + src20[1] * src20[1]) + src20[2] * src20[2]);
    u32 *g = (u32 *)D_001F2390;
    u32 *d10 = (u32 *)dst10;
    u32 *s30 = (u32 *)(obj + 0x30);
    u32 *s20 = (u32 *)(obj + 0x20);
    u32 *p1;
    u8 mode;

    dst10[0] = src20[0] * inv;
    dst10[1] = src20[1] * inv;
    dst10[2] = src20[2] * inv;
    dst10[3] = 0.0f;

    g[0] = d10[0]; g[1] = d10[1]; g[2] = d10[2]; g[3] = d10[3];

    if (obj != D_001EABA0) {
        f32 *f30 = (f32 *)(obj + 0x30);
        f32 scale = 0.0078125f; /* 0x3c000000 */
        f30[0] *= scale;
        f30[1] *= scale;
        f30[2] *= scale;
        f30[3] *= scale;
    }

    g[16] = s30[0]; g[17] = s30[1]; g[18] = s30[2]; g[19] = 0u;
    g[4] = 0u; g[5] = 0u; g[6] = 0u; g[7] = 0u;
    g[8] = 0u; g[9] = 0u; g[10] = 0u; g[11] = 0u;
    g[12] = 0u; g[13] = 0u; g[14] = 0u; g[15] = 0x3f800000u;
    g[20] = 0u; g[21] = 0u; g[22] = 0u; g[23] = 0u;
    g[24] = 0u; g[25] = 0u; g[26] = 0u; g[27] = 0u;
    g[28] = 0x3ecccccdU;
    g[29] = 0x3ecccccdU;
    g[30] = 0x3ecccccdU;
    g[31] = 0x3f800000u;
    D_001F2390[0x90] = 1u;
    D_001F2390[0x91] = 1u;
    D_001F2390[0x92] = 0u;

    p1 = (u32 *)D_001ED120;
    p1[0] = s20[0]; p1[1] = s20[1]; p1[2] = s20[2]; p1[3] = s20[3];
    p1 = (u32 *)(D_001ED120 + 0x10);
    p1[0] = s30[0]; p1[1] = s30[1]; p1[2] = s30[2]; p1[3] = s30[3];

    mode = obj[8];
    if (mode == 0u) {
        D_001ED120[0x1b80] = 0u;
    } else {
        u8 m1;
        D_001ED120[0x1b80] = 1u;
        m1 = (u8)(obj[8] - 1u);
        D_001ED120[0x192c] = m1;
        if (m1 == 3u || m1 == 4u) {
            D_001ED9F4[0x14] = 1u;
        } else {
            D_001ED9F4[0x14] = 0u;
        }
    }
}
