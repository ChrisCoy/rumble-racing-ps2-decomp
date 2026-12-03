/* @orig func_00136440 0x00136440 */
#include "ps2types.h"

/*
 * func_00136440
 * Initializes engine/vehicle curve parameters and physics lookup tables
 * based on input config data structures.
 */
void car_engine_init_curve(u32 unused, u32 *out, u32 *in) {
    u8 *data;
    f32 f_scale;
    s32 count;
    s32 i;
    u32 *table;

    out[2] = *in;
    out[0] = *(u8 *)out[2] & 0x7f;
    out[1] = in[2];
    out[0x35] = 0x3f800000; /* 1.0f */

    data = (u8 *)out[2];
    if ((*data & 0x80) == 0) {
        *(f32 *)(data + 0x18) = (*(f32 *)(data + 0x18) * 0.057003573f) / 100.0f;
        *(f32 *)(data + 0x14) = 100.0f / (*(f32 *)(data + 0x14) * 0.057003573f);

        for (i = 0; i < 5; i++) {
            *(f32 *)(data + 0x20 + i * 4) = *(f32 *)(data + 0x20 + i * 4) * 93.8666f * 0.0008f;
        }
        *data |= 0x80;
    }

    {
        f32 f_val = (*(f32 *)(out[2] + 4) / 1000.0f) * 4096.0f;
        s32 val_int = (s32)f_val;
        if (val_int & 1) {
            count = (val_int >> 12) + 1;
        } else {
            count = val_int >> 12;
        }
    }

    for (i = 0; i < count - 1; i++) {
        f32 x0 = (f32)i * 1000.0f;
        f32 x1 = (f32)(i + 1) * 1000.0f;
        f32 x2 = (f32)(i + 2) * 1000.0f;

        u8 *elem = (u8 *)out[2] + i * 4;
        f32 y0 = *(f32 *)(elem + 0x34) * 0.057003573f;
        f32 y1 = *(f32 *)(elem + 0x38) * 0.057003573f;
        f32 y2 = *(f32 *)(elem + 0x3c) * 0.057003573f;

        f32 dx1_sq = x1 * x1 - x0 * x0;
        f32 dy1 = y1 - y0;
        f32 r = (x2 * x2 - x0 * x0) / dx1_sq;

        f32 a = ((y2 - y0) - r * dy1) / ((x2 - x0) - r * (x1 - x0));
        f32 b = (dy1 - a * (x1 - x0)) / dx1_sq;
        f32 c = y0 - x0 * (b * x0) - a * x0;

        *(f32 *)&out[i * 3 + 4] = a;
        *(f32 *)&out[i * 3 + 3] = b;
        *(f32 *)&out[i * 3 + 5] = c;
    }

    table = out + i * 3;
    table[3] = table[0];
    table[4] = table[1];
    table[5] = table[2];
    table[6] = table[3];
    table[7] = table[4];
    table[8] = table[5];

    out[0x3f] = 0;
    *(u8 *)((u8 *)out + 0xdc) = 0xff;
    out[0x42] = 0;
    out[0x36] = 0;
    out[0x34] = 0;
    out[0x33] = 0;
    out[0x40] = 0;
    out[0x41] = 0;
    out[0x43] = 0;
    *(f32 *)&out[0x44] = *(f32 *)&out[5] * 2.0f;
    out[0x45] = 0;
    out[0x46] = 0;

    for (i = 0; i < 5; i++) {
        f32 v = (*(f32 *)(out[2] + 4) * 0.935f * *(f32 *)(out[2] + 4) * 0.1046666f) / *(f32 *)(out[2] + 0x20 + i * 4);
        /* Note: Original code computes: *(f32 *)(in + 1) * 0.935f * *(f32 *)(out[2] + 4) * 0.1046666f */
        f32 num = (*(f32 *)((u8 *)in + 4) * 0.935f) * (*(f32 *)(out[2] + 4) * 0.1046666f);
        *(f32 *)&out[0x39 + i] = num / *(f32 *)(out[2] + 0x20 + i * 4);
        if (i == 0) {
            *(f32 *)&out[0x39] = -*(f32 *)&out[0x39];
        }
    }

    out[0x3e] = 0x417c503c;
}
