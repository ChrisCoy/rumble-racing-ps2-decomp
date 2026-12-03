/* @orig func_0012FB80 0x0012FB80 */
#include "ps2types.h"

extern void fx_emitter_load_preset(u8 *desc, s32 preset_idx);

/* Initializes an FX emitter descriptor with count/life/scale params and loads preset `preset_idx`. */
void fx_emitter_desc_init_preset(u8 *desc, s32 preset_idx, u32 max_particles, f32 max_life, f32 max_scale)
{
    *(u32 *)(desc + 0x00) = 0;
    *(u32 *)(desc + 0x04) = 0;
    *(u32 *)(desc + 0x08) = 0x00200000u;
    *(u32 *)(desc + 0x0c) = max_particles;
    *(u32 *)(desc + 0x28) = 0;
    *(f32 *)(desc + 0x2c) = max_life;
    *(u32 *)(desc + 0x30) = 0;
    *(f32 *)(desc + 0x34) = max_scale;
    *(u32 *)(desc + 0x38) = 0;
    *(u32 *)(desc + 0x3c) = 0x3fc90fdbu; /* pi/2 */
    *(u32 *)(desc + 0x1c) = 0;
    *(u32 *)(desc + 0x20) = 0;
    *(u32 *)(desc + 0x24) = 0;
    *(u32 *)(desc + 0x40) = 0;
    *(u32 *)(desc + 0x70) = 0;
    *(u32 *)(desc + 0x74) = 0;
    *(u32 *)(desc + 0x78) = 0;
    *(u32 *)(desc + 0x7c) = 0;
    *(u32 *)(desc + 0x10) = 0;
    *(u32 *)(desc + 0x14) = 0;
    *(u32 *)(desc + 0x18) = 0;
    *(u32 *)(desc + 0x80) = 0;
    *(u32 *)(desc + 0x50) = 0x3fa00000u; /* 1.25f */
    fx_emitter_load_preset(desc, preset_idx);
}
