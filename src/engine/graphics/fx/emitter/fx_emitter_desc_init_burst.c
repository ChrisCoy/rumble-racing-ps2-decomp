/* @orig func_0012FBF0 0x0012FBF0 */
#include "ps2types.h"

/* Initializes a burst-style FX emitter descriptor (flags 0x00C01800, default capacity 256). */
void fx_emitter_desc_init_burst(u8 *desc, s32 model_id, s32 capacity, f32 vel_x, f32 vel_y, f32 spread, f32 cone_angle, f32 life)
{
    f32 step_rate;

    *(u32 *)(desc + 0x00) = 0;
    *(u32 *)(desc + 0x04) = 0;
    *(u32 *)(desc + 0x08) = 0x00c01800u;
    if (capacity == 0) {
        capacity = 0x100;
    }
    *(s32 *)(desc + 0x0c) = capacity;
    *(u32 *)(desc + 0x10) = 0x3c87fcb9u; /* ~1/60 */
    *(s32 *)(desc + 0x14) = model_id;
    *(f32 *)(desc + 0x28) = life / 2.0f;
    *(f32 *)(desc + 0x2c) = life;
    *(u32 *)(desc + 0x30) = 0;
    step_rate = *(f32 *)(desc + 0x10);
    *(f32 *)(desc + 0x34) = life * step_rate;
    *(u32 *)(desc + 0x38) = 0;
    *(f32 *)(desc + 0x3c) = cone_angle / 2.0f;
    *(f32 *)(desc + 0x1c) = vel_x;
    *(f32 *)(desc + 0x20) = vel_y;
    *(u32 *)(desc + 0x24) = 0;
    *(f32 *)(desc + 0x40) = spread;
    *(u32 *)(desc + 0x70) = 0;
    *(u32 *)(desc + 0x74) = 0;
    *(u32 *)(desc + 0x78) = 0;
    *(u32 *)(desc + 0x7c) = 0;
    *(u32 *)(desc + 0x18) = 3;
    *(u32 *)(desc + 0x80) = 0;
    *(u32 *)(desc + 0x50) = 0x3fa00000u; /* 1.25f */
}
