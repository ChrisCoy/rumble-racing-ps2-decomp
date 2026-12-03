/* @orig func_001D7660 0x001D7660 */
#include "ps2types.h"

typedef struct {
    u32 data[4];
} QuadWord;

typedef struct {
    QuadWord header;
    u32 field_10;
    f32 field_14;
    f32 field_18;
    f32 field_1c;
    f32 r;
    f32 g;
    f32 b;
    f32 alpha;
    f32 duration;
    u32 field_34;
} SourceConfig;

typedef struct {
    u32 next;
    u8 pad04[12];
    QuadWord header;
    u32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    u32 color;
    f32 field_34;
    f32 field_38;
    f32 field_3c;
    u32 field_40;
} TargetEntity;

extern void *heap_alloc(s32 size, s32 alignment, s32 flags);

/**
 * Allocates and initializes an entity (80 bytes) from source configuration parameters.
 * Computes packed RGBA color, interpolated step sizes, and initial bounds.
 */
TargetEntity *fx_wave_alloc(SourceConfig *src) {
    TargetEntity *dst = (TargetEntity *)heap_alloc(0x50, 2, 0x40);

    if (dst != NULL) {
        dst->header = src->header;
        dst->field_20 = src->field_10;
        dst->field_40 = src->field_34;
        dst->field_24 = src->field_14;
        dst->field_34 = src->alpha;
        dst->field_2c = src->field_1c;

        dst->color = ((u32)(src->b * 255.0f) << 16) |
                     ((u32)(src->g * 255.0f) << 8) |
                      (u32)(src->r * 255.0f);

        dst->field_38 = -dst->field_34 / src->duration;
        dst->field_3c = (src->field_18 - src->field_14) / src->duration;
        dst->field_28 = dst->field_24 + dst->field_2c;

        dst->color = ((u32)(dst->field_34 * 255.0f) << 24) | (dst->color & 0x00FFFFFF);
        dst->next = 0;
    }

    return dst;
}
