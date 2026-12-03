/* @orig func_0017C120 0x0017C120 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern f32 ai_query_ground_height(void *a0, void *a1);
extern void track_query_ground(void *a0, void *a1, void *a2);
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out);

/*
 * func_0017C120
 *
 * Updates spatial / orientation state: checks flags at offset 0x154.
 * If 0x100 is set, either delegates to func_0017C090 (if 0x80 set) or
 * calls func_00162670, resets/smooths stack vector against 0x20-0x28,
 * then calls func_00121780 with floats at 0x168, 0x174, 0x180 and pointer at 0x10.
 */
void ai_vehicle_update_pose(u8 *obj)
{
    u32 flags = *(u32 *)(obj + 0x154);

    if (flags & 0x100) {
        if (flags & 0x80) {
            *(f32 *)(obj + 0x44) = ai_query_ground_height(obj + 0xb4, obj + 0x40);
        } else {
            f32 stackVec[4] __attribute__((aligned(16)));

            track_query_ground(obj + 0xb4, obj + 0x40, stackVec);

            if (*(s32 *)(obj + 0xb4) == 0) {
                *(u32 *)(obj + 0xb4) = *(u32 *)(obj + 0x1b8);
                stackVec[0] = 0.0f;
                stackVec[1] = 1.0f;
                stackVec[2] = 0.0f;
                stackVec[3] = 0.0f;
            }

            stackVec[0] = (stackVec[0] + *(f32 *)(obj + 0x20) * 3.0f) * 0.25f;
            stackVec[1] = (stackVec[1] + *(f32 *)(obj + 0x24) * 3.0f) * 0.25f;
            stackVec[2] = (stackVec[2] + *(f32 *)(obj + 0x28) * 3.0f) * 0.25f;
        }
    }

    math_euler_to_matrix(*(f32 *)(obj + 0x168), *(f32 *)(obj + 0x174), *(f32 *)(obj + 0x180), obj + 0x10);
}
