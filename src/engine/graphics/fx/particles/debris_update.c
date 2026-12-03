/* @orig func_001C2A60 0x001C2A60 */
#include "ps2types.h"

extern void util_mem_copy(s32 a0, s32 a1, s32 a2); /* func_00120330 */
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out); /* func_00121780 */
extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal); /* func_00162670 */

extern u32 D_001F4B90;
extern u32 D_001EF384;

/* VU0 vmaddx.xyz + vmove.w: updates xyz only, preserving w bits verbatim */
static inline void vu0_accumulate_step(f32 *dst, const f32 *vel, f32 dt) {
    dst[0] += vel[0] * dt;
    dst[1] += vel[1] * dt;
    dst[2] += vel[2] * dt;
}

static inline void vu0_scale_step(f32 *vec, f32 scale) {
    vec[0] *= scale;
    vec[1] *= scale;
    vec[2] *= scale;
}

void debris_update(void *obj, f32 dt) {
    u8 *base = (u8 *)obj;
    s32 count;
    s32 active_count;
    s32 i;
    u8 *buf_curr;
    u8 *buf_next;
    s32 elem_size;
    s32 next_offset;

    u32 ping_pong = D_001F4B90;
    count = *(s32 *)(base + 0xC);

    buf_curr = *(u8 **)(base + (ping_pong ^ 1) * 8 + 0x20);
    buf_next = *(u8 **)(base + (ping_pong ^ 1) * 8 + 0x24);
    next_offset = *(s32 *)(base + ping_pong * 8 + 0x20);

    elem_size = (count << 4) + 0x120;
    util_mem_copy((s32)buf_curr, next_offset, elem_size);

    for (i = 0; i < 6; i++) {
        f32 *pos = (f32 *)(base + i * 0x20 + 0x30);
        f32 *vel = (f32 *)(base + i * 0x20 + 0x40);

        vu0_accumulate_step(pos, vel, dt);

        math_euler_to_matrix(pos[0], pos[1], pos[2], (void *)(buf_next + i * 0x30));
    }

    active_count = *(s32 *)(base + 0xC);
    for (i = 0; i < *(s32 *)(base + 0xC); i++) {
        u8 *curr_elem = buf_curr + (i << 4);
        u8 *sub_elem = *(u8 **)(base + 0xF0) + (i << 5);

        if (*(f32 *)(curr_elem + 4) <= *(f32 *)(sub_elem + 0x10)) {
            active_count--;
            *(u32 *)(curr_elem + 0xC) = 0;
        } else {
            if (((D_001EF384 ^ (u32)i) & 0x1F) == 0) {
                *(f32 *)(sub_elem + 0x10) = track_query_ground((u16 **)(sub_elem + 0x14), (f32 *)curr_elem, NULL);
                if (*(s32 *)(sub_elem + 0x14) == 0) {
                    *(u32 *)(sub_elem + 0x10) = 0;
                }
            }

            *(f32 *)(sub_elem + 4) += *(f32 *)(base + 0xF4) * dt;

            {
                f32 scale = 1.0f - (*(f32 *)(base + 0xF8) * dt);
                vu0_scale_step((f32 *)sub_elem, scale);
            }

            vu0_accumulate_step((f32 *)curr_elem, (f32 *)sub_elem, dt);
        }
    }

    if (active_count == 0) {
        *(u32 *)(base + 4) |= 0x80000000;
    }
}
