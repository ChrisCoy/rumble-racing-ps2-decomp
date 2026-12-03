/* @orig func_00175790 0x00175790 */
#include "ps2types.h"

/* Forward declarations */
struct Node;
extern struct Node *res_find(s32 key1, s32 key2);
extern void actor_base_dispatch(s32 arg0, void *arg1, u32 arg2, s32 flag);
extern u64 heap_alloc(s32 arg0, s32 arg1, s32 arg2);
extern s32 car_build_body_and_physics(void *arg0, s32 arg1, void *arg2, u32 arg3);
extern void cam_bind_target_car(s32 arg0, void *arg1);
extern void track_light_state_init(s32 arg0);
extern void track_light_grid_sample(u8 *obj, u8 *colorSrc, void **adjacentObjs);

extern s32 D_001F21D0;
extern u8 D_001F2177[];
extern u8 D_001F21BF;
extern u8 D_001F27F0[];

/**
 * Initializes object subsystem state, sets up timing/slot parameters,
 * allocates resources, and configures channel properties based on mode flags.
 */
void car_actor_init(u8 *obj, u32 param_2) {
    s32 nodeVal;
    u64 res;
    s32 targetId;
    s32 i;
    u8 flag;
    volatile u8 frame_pad[16];   /* match the original 0x30 frame: callees store stack addresses into the object */
    frame_pad[0] = 0;

    actor_base_dispatch(2, obj, param_2, 0);   /* por $a3,$zero,$zero at 0x1757AC */

    nodeVal = *(s32 *)res_find(0x6F336420, *(u16 *)(obj + 0xC0));

    *(s8 *)(obj + 0x137) = (s8)(*(s8 *)(obj + 0xC0) - 0x2710);
    flag = *(u8 *)(obj + 0x137);

    *(u8 *)(obj + 0xF1) = flag;
    *(u8 *)(obj + 0xF0) = flag;
    *(u16 *)(obj + 0xF2) = 0;
    *(s32 *)(obj + 0xF8) = 0;
    *(s32 *)(obj + 0xF4) = 0;
    *(s32 *)(obj + 0xFC) = 0;
    *(s32 *)(obj + 0x100) = -1;
    *(s32 *)(obj + 0x104) = 0;
    *(s32 *)(obj + 0x108) = 0xE10;
    *(s32 *)(obj + 0x10C) = 0;
    *(s32 *)(obj + 0x110) = 0;
    *(s32 *)(obj + 0x120) = 0;

    for (i = 0; i < 2; i++) {
        *(s8 *)(obj + i + 0x134) = -1;
        *(s32 *)(obj + (i * 4) + 0x124) = 0;
        *(s32 *)(obj + (i * 4) + 0x12C) = 0;
    }

    *(u8 *)(obj + 0x136) = 0;
    *(s32 *)(obj + 0xD8) = 0;

    res = heap_alloc(0xA0, 2, 0x10);
    *(s32 *)(obj + 0xEC) = car_build_body_and_physics(obj, nodeVal, D_001F27F0, res);

    *(u32 *)(obj + 0x88) |= 1;

    if (*(u8 *)(obj + 0xC6) == 1) {
        cam_bind_target_car(**(u8 **)(obj + 0x158), obj);
        targetId = *(s32 *)(obj + 0x84);
    } else {
        if (D_001F21D0 == 0) {
            u8 mask = D_001F2177[(u32)*(u8 *)(obj + 0x137) * 8];
            if ((mask & 1) == 0) {
                if (D_001F21BF != 0 && (mask & 2) != 0) {
                    cam_bind_target_car(1, obj);
                }
            } else {
                cam_bind_target_car(0, obj);
            }
        }
        targetId = *(s32 *)(obj + 0x84);
    }

    track_light_state_init(targetId);
    track_light_grid_sample(obj + 0x10, *(u8 **)(obj + 0xB4), NULL);
}
