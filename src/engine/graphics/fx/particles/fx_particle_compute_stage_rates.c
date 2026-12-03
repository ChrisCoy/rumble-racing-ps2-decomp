/* @orig func_00172F70 0x00172F70 */
#include "ps2types.h"

/**
 * Computes 3-stage particle interpolation rates (+0x40, +0x4C, +0x58) from stage
 * values (+0x1C, +0x28, +0x34) and stage durations `stage_dt[0..2]`, then computes
 * the overall lifetime rate at +0x18 from (+0x14 - +0x10) / total_duration.
 *
 * @orig func_00172F70
 */
void fx_particle_compute_stage_rates(u8 *emitter, const f32 *stage_dt)
{
    s32 i;
    f32 total_dt;

    for (i = 0; i < 3; i++) {
        f32 dt = stage_dt[i];
        if (dt < 0.0625f) {
            *(u32 *)(emitter + 0x40 + i * 4) = 0;
            *(u32 *)(emitter + 0x4C + i * 4) = 0;
            *(u32 *)(emitter + 0x58 + i * 4) = 0;
        } else if (i == 2) {
            *(f32 *)(emitter + 0x40 + i * 4) = -*(f32 *)(emitter + 0x1C + i * 4) / dt;
            *(f32 *)(emitter + 0x4C + i * 4) = *(f32 *)(emitter + 0x28 + i * 4) / dt;
            *(f32 *)(emitter + 0x58 + i * 4) = -*(f32 *)(emitter + 0x34 + i * 4) / dt;
        } else {
            *(f32 *)(emitter + 0x40 + i * 4) = (*(f32 *)(emitter + 0x20 + i * 4) - *(f32 *)(emitter + 0x1C + i * 4)) / dt;
            *(f32 *)(emitter + 0x4C + i * 4) = (*(f32 *)(emitter + 0x2C + i * 4) - *(f32 *)(emitter + 0x28 + i * 4)) / dt;
            *(f32 *)(emitter + 0x58 + i * 4) = (*(f32 *)(emitter + 0x38 + i * 4) - *(f32 *)(emitter + 0x34 + i * 4)) / dt;
        }
    }

    total_dt = (stage_dt[0] + stage_dt[1]) + stage_dt[2];
    *(f32 *)(emitter + 0x18) = total_dt;
    if (total_dt != 0.0f) {
        *(f32 *)(emitter + 0x18) = (*(f32 *)(emitter + 0x14) - *(f32 *)(emitter + 0x10)) / total_dt;
    }
}
