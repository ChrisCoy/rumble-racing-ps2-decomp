/* @orig func_0017D620 0x0017D620 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern f32 ai_query_ground_height(void *a0, void *a1);

/*
 * func_0017D620
 *
 * Updates a floating point progress / distance value towards a target based on
 * state flags and delta time, clamping and updating state flags upon completion.
 */
s32 ai_vehicle_step_height(u8 *obj, s32 delta_time)
{
    u32 flags;
    u8 *sub;
    f32 current;
    f32 target;
    f32 step;
    f32 t;
    f32 p0;
    f32 p1;

    flags = *(u32 *)(obj + 0x154);
    sub = obj + 0xf0;

    if (!(flags & 0x20)) {
        if (!(flags & 8)) {
            return 0;
        }

        current = *(f32 *)(obj + 0x44);

        if (*(f32 *)(sub + 0x28) > 0.0f) {
            t = *(f32 *)(sub + 0x24) / *(f32 *)(sub + 0x28);
        } else {
            t = 1.0f;
        }

        p0 = *(f32 *)(*(u8 **)(sub + 0x00) + (*(s16 *)(sub + 0x70) << 5) + 8);
        p1 = *(f32 *)(*(u8 **)(sub + 0x00) + (*(s16 *)(sub + 0x6c) << 5) + 8);

        target = *(f32 *)(sub + 0x38) + p0 + t * (p1 - p0);

        if (current < target) {
            step = (*(f32 *)(sub + 0x4c) * (f32)delta_time) / 1200.0f * 2.0f;
            current += step;
        }

        if (current < target) {
            *(f32 *)(obj + 0x44) = current;
        } else {
            *(u32 *)(sub + 0x64) &= ~8;
            *(f32 *)(sub + 0x50) = *(f32 *)(sub + 0x4c);
            *(u32 *)(sub + 0x68) = 0;
            *(u32 *)(obj + 0xd8) = 0x38833c2a;
        }

        return 1;
    }

    if (flags & 8) {
        return 0;
    }

    current = *(f32 *)(obj + 0x44);
    target = ai_query_ground_height(obj + 0xb4, obj + 0x40);

    if (target < current) {
        step = (*(f32 *)(sub + 0x4c) * (f32)delta_time) / 1200.0f * 2.0f;
        current -= step;
    }

    if (!(target < current)) {
        *(u32 *)(sub + 0x64) |= 8;
        current = target;
    }

    *(f32 *)(obj + 0x44) = current;
    return 1;
}
