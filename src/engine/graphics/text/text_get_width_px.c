/* @orig func_001A4E20 0x001A4E20 */
#include "ps2types.h"

extern f32 text_get_width(const char *str);

/**
 * text_get_width_px - text_get_width(str) converted to pixels (width units * 512.0f), truncated to int.
 * @orig func_001A4E20
 */
s32 text_get_width_px(const char *str) {
    union {
        u32 u;
        f32 f;
    } scale;
    f32 value = text_get_width(str);

    scale.u = 0x44000000; /* 512.0f */
    return (s32)(scale.f * value);
}
