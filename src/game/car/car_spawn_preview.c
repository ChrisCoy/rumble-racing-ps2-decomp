/* @orig func_0017EBD0 0x0017EBD0 */
#include "ps2types.h"

/* Forward declarations of callees */
extern void *heap_alloc(s32 size, s32 alignment, s32 flags); /* func_00120E60 */
extern void *car_build_body_and_physics(u8 *obj, u8 *arg1, void *arg2, u32 arg3); /* func_0017ED20 */
extern void track_light_state_init(s32 arg0); /* func_00160840 */
extern void track_light_grid_sample(void *arg0, s32 arg1, void **adjacentObjs); /* func_00160290 */

/*
 * func_0017EBD0:
 * Initializes and allocates sub-structures for an entity / object.
 * Allocates 0x160 bytes for the primary object and 0x40 bytes for a secondary header,
 * sets up default properties, copies a 128-bit vector / transform, calls setup functions,
 * and configures flags and float constants.
 */
void *car_spawn_preview(u32 param_1, u128 *param_2, u32 param_3, u8 *param_4, u32 param_5) {
    u8 *primary;
    u8 *sub;
    /* One local so the GCC frame is 0x48 + 7 saved regs * 8 = 0x80, as the original (callees read stale stack
     * below it). sp stays 16-aligned (frames are rounded to 16), so +0x30 is 16-aligned for the callee's lqc2. */
    u8 frame_area[0x48] __attribute__((aligned(8)));
    f32 *stackVec = (f32 *)(frame_area + 0x30);
    u8 *result;

    primary = (u8 *)heap_alloc(0x160, 2, 0x40);
    sub = (u8 *)heap_alloc(0x40, 2, 0x10);

    *(void **)(primary + 0x158) = sub;
    *(s32 *)(sub + 0x18) = -1;
    *(s32 *)(sub + 0x30) = 0;
    *(u8 *)(sub + 1) = 0;
    *(u8 *)(sub + 0) = (u8)param_1;   /* sb: only the low byte (callers may pass dirty upper bits) */
    *(s32 *)(sub + 0x10) = 0;
    *(s32 *)(sub + 0xc) = 0;
    *(u8 *)(sub + 3) = 0;

    *(s32 *)(primary + 0xb4) = 0;
    *(u16 *)(primary + 0xc0) = (u16)param_3;
    *(s8 *)(primary + 0x137) = (s8)(*(s8 *)(primary + 0xc0) - 0x10);

    *(u128 *)(primary + 0x40) = *param_2;

    stackVec[0] = 0.0f;
    stackVec[1] = 0.0f;
    stackVec[2] = 1.0f;
    stackVec[3] = 0.0f;

    result = (u8 *)car_build_body_and_physics(primary, param_4, stackVec, param_5);

    track_light_state_init(*(s32 *)(primary + 0x84));
    track_light_grid_sample(primary + 0x10, *(s32 *)(primary + 0xb4), 0);

    *(u32 *)(result + 0x9f4) |= 0xc0000000;
    *(f32 *)(result + 0x710) = 1.0f;
    *(f32 *)(result + 0x714) = 1.0f;
    *(f32 *)(result + 0x718) = 0.75f;
    *(f32 *)(result + 0x71c) = 0.75f;

    return result;
}
