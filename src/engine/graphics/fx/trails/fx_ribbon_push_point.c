#include "ps2types.h"

#define FX_RIBBON_MAX_POINTS 20

/*
 * fx_ribbon_push_point (@orig func_001BE550)
 *
 * Appends a world-space trail point to a ribbon's 20-entry circular buffer
 * (+0x40, stride 0x20). Evicts oldest points once the accumulated duration
 * (+0x2CC) reaches max_lifetime (+0x20) or the ring is full, then transforms
 * the ribbon's local offset (+0x10) by the parent matrix (+0x180) via VU0.
 */
void fx_ribbon_push_point(u8 *ribbon, u8 *parent_obj, f32 dt)
{
    f32 *total_time = (f32 *)(ribbon + 0x2cc);
    f32 max_lifetime = *(f32 *)(ribbon + 0x20);
    s8 *tail = (s8 *)(ribbon + 0x2c4);
    s8 *head = (s8 *)(ribbon + 0x2c5);
    s8 *count = (s8 *)(ribbon + 0x2c6);

    *total_time += dt;

    while (*count != 0) {
        if (*total_time < max_lifetime && *count != FX_RIBBON_MAX_POINTS) {
            break;
        }
        *total_time -= *(f32 *)(ribbon + (*head << 5) + 0x50);
        *head += 1;
        if (*head == FX_RIBBON_MAX_POINTS) {
            *head = 0;
        }
        *count -= 1;
    }

    *tail += 1;
    if (*tail == FX_RIBBON_MAX_POINTS) {
        *tail = 0;
    }
    *count += 1;

    {
        void *point_out = ribbon + (*tail << 5) + 0x40;
        ps2_vmul_mat4x4_v4((f32 *)point_out, (const f32 *)(parent_obj + 0x180), (const f32 *)(ribbon + 0x10));
    }

    *(f32 *)(ribbon + (*tail << 5) + 0x50) = dt;
}
