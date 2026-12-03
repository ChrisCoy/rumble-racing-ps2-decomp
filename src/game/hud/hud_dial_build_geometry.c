/* @orig func_001D4D40 0x001D4D40 */
#include "ps2types.h"

static inline f32 u2f(u32 u) { union { u32 u; f32 f; } x = { u }; return x.f; }

/*
 * func_001D4D40
 * Computes a 12-point circular/elliptical geometry table around an object,
 * setting up coordinates, bounding vertices, normals/colors, and texture coordinates.
 */
void hud_dial_build_geometry(u8 *obj) {
    u8 *subObj = *(u8 **)(obj + 0x604);
    f32 scale = *(f32 *)(obj + 0x63c);

    u16 val_3e = *(u16 *)(subObj + 0x3e);
    u16 val_40 = *(u16 *)(subObj + 0x40);

    f32 f6 = (((u2f(0x3b000000) * (f32)val_3e) * 0.5f) * u2f(0x3f333333)) * scale;
    f32 f7 = (((u2f(0x3b124925) * (f32)val_40) * 0.5f) * 0.75f) * scale;

    f32 *out0 = (f32 *)obj;
    f32 *out1 = (f32 *)(obj + 0xc0);
    f32 *out2 = (f32 *)(obj + 0x240);
    f32 *out3 = (f32 *)(obj + 0x3c0);

    f32 angle = 0.0f;

    for (s32 i = 0; i < 12; i++) {
        f32 scaled_angle = u2f(0x4522f983) * angle;
        s32 idx = (s32)scaled_angle;
        f32 *trig_tbl = (f32 *)GP32(0x954);
        f32 factor = *(f32 *)(obj + 0x5f0);
        f32 cur_scale = *(f32 *)(obj + 0x63c);

        f32 sin_val = trig_tbl[idx & 0x3fff] * factor;
        f32 cos_val = (-trig_tbl[(idx + 0x1000) & 0x3fff]) * factor;

        f32 x = cur_scale * sin_val;
        f32 y = u2f(0x3f8ccccd) * (cur_scale * cos_val);

        out0[0] = x;
        out0[1] = y;
        out0[2] = 1.0f;
        out0[3] = 1.0f;
        out0 += 4;

        if (out1 != NULL) {
            out1[0] = x - f6;
            out1[1] = y - f7;
            out1[2] = 1.0f;
            out1[3] = 1.0f;
            out1[4] = x + f6;
            out1[5] = y + f7;
            out1[6] = 1.0f;
            out1[7] = 1.0f;
        }

        if (out2 != NULL) {
            out2[0] = 0.0f;
            out2[1] = 0.0f;
            out2[2] = 0.0f;
            out2[3] = 1.0f;
            out2[4] = 1.0f;
            out2[5] = 1.0f;
            out2[6] = 0.0f;
            out2[7] = 1.0f;
        }

        out3[0] = 0.5f;
        out3[1] = 0.5f;
        out3[2] = 0.5f;
        out3[3] = 0.5f;
        out3[4] = 0.5f;
        out3[5] = 0.5f;
        out3[6] = 0.5f;
        out3[7] = 0.5f;

        angle += u2f(0x3f060a92);
        out1 += 8;
        out2 += 8;
        out3 += 8;
    }
}
