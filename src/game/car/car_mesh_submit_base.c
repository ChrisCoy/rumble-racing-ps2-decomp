/* @orig func_0013DBE0 0x0013DBE0 */
#include "ps2types.h"

/* Forward declarations */
extern void scene_queue_object(void *ptr, s32 val); /* func_0016BA20 */
extern s32 D_00000AE0;

/* Stack layout of the original (frame 0x30): s0 at sp+0, s1 at 0x10, ra at 0x20 (GCC saves it above save[]). 00168580
 * later copies these never-initialised bytes to the draw packets (tree 00166480). */
register u64 r_s0 __asm__("$16");
register u64 r_s1 __asm__("$17");

/*
 * func_0013DBE0
 * Updates / processes sub-structures based on flags in the primary object
 * and invokes an optional callback if present.
 */
void car_mesh_submit_base(u8 *obj_arg, s32 param_2)
{
    volatile u64 save[4];

    save[0] = r_s0;
    save[1] = 0;
    save[2] = r_s1;
    save[3] = 0;
    r_s1 = (u64)(s64)(s32)obj_arg;
    r_s0 = (u64)(s64)param_2;
#define obj ((u8 *)(u32)r_s1)
    {
    u8 *primary = *(u8 **)obj;

    scene_queue_object(primary, -1);

    if (*(s8 *)(primary + 0x88) < 2) {
        scene_queue_object(obj + 0x380, *(s8 *)(*(u8 **)obj + 0x88));
        scene_queue_object(obj + 0x410, *(s8 *)(*(u8 **)obj + 0x88));
        scene_queue_object(obj + 0x4A0, *(s8 *)(*(u8 **)obj + 0x88));
        scene_queue_object(obj + 0x530, *(s8 *)(*(u8 **)obj + 0x88));

        if (*(s8 *)(*(u8 **)obj + 0x88) == 0) {
            if (*(void **)(obj + 0x1B0) != NULL) {
                scene_queue_object(obj + 0x140, 0);
            }

            if (*(void **)(obj + 0x120) != NULL && D_00000AE0 < 2) {
                scene_queue_object(obj + 0xB0, 0);
            }

            if (*(void **)(obj + 0x2D0) != NULL) {
                scene_queue_object(obj + 0x260, 0);
            }

            if (*(void **)(obj + 0x360) != NULL) {
                scene_queue_object(obj + 0x2F0, 0);
            }
        }
    }

    void *callbackObj = *(void **)(obj + 0x5D0);
    if (callbackObj != NULL) {
        void (*callback)(void *, s32) = *(void (**)(void *, s32))((u8 *)callbackObj + 8);
        callback(callbackObj, (s32)r_s0);
    }
    }

    r_s0 = save[0];
    r_s1 = save[2];
#undef obj
}
