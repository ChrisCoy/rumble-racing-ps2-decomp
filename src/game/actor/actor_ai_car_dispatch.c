/* @orig func_0017A4E0 0x0017A4E0 */
#include "ps2types.h"

/* Forward declarations of external functions */
extern s32 ai_car_init_state(void *obj, void *arg); /* func_00179E50 */
extern s32 cam_director_is_car_visible(s32 arg0, s32 arg1); /* func_0015DAA0 */
extern void *track_light_grid_sample(void *arg0, s32 arg1, void *arg2); /* func_00160290 */
extern void car_submit_visual_mesh(void *arg0); /* func_001398D0 */
extern void heap_free(void *arg0); /* func_00121230 */
extern s32 actor_base_dispatch(u32 cmd, void *obj, void *arg3, s32 flag); /* func_0016D0A0 */

/* Global data references */
extern void *g_scene_mgr; /* D_001EB0A8 */
extern u8 D_001F21BC[];
extern s32 D_001F21D0;

/*
 * func_0017A4E0: Message/command handler dispatcher for an object.
 * Dispatches on (cmd & 0xFF) across cases 0..8, forwarding unhandled
 * or fallthrough messages to func_0016D0A0.
 */
s32 actor_ai_car_dispatch(s32 cmd, u8 *obj, u8 *param, void *extra)
{
    u32 opcode = (u32)(cmd & 0xff);

    switch (opcode) {
    case 1:
        return 0x160;

    case 2:
        ai_car_init_state(obj, param);
        return 0;

    case 3:
    {
        s32 val = 0;
        u8 **ptr1 = (u8 **)g_scene_mgr;
        u8 *ptr2 = ptr1[1];
        s32 offset = *(s32 *)(ptr2 + 0x1194);

        if ((D_001F21BC[offset] == 0) || (D_001F21D0 != 1)) {
            val = offset;
        }

        if (cam_director_is_car_visible(val, *(s32 *)(obj + 0xa8)) != 0) {
            u8 *subObj = *(u8 **)(obj + 0xec);
            track_light_grid_sample(obj + 0x10, *(s32 *)(obj + 0xb4), subObj + 0x270);
            car_submit_visual_mesh(*(void **)(obj + 0xec));
        }
        return 0;
    }

    case 5:
    {
        heap_free(*(void **)(obj + 0x84));
        void *child = *(void **)(obj + 0x158);
        if (child != NULL) {
            heap_free(child);
            *(void **)(obj + 0x158) = NULL;
        }
        break;
    }

    case 6:
        return 0;

    case 8:
    {
        if (param != NULL) {
            u8 *target = *(u8 **)(obj + 0x158);
            u8 tag = *(u8 *)(param + 0xc6);

            if (tag == 7) {
                *(void **)(target + 0x90) = param;
                *(s32 *)(target + 0x68) = 0xe10;
                break;
            } else if (tag == 1) {
                if (*(u8 *)(target + 0x3e) != 2 &&
                    *(u8 *)(target + 0x40) == 0 &&
                    *(u8 *)(target + 0x41) == 0) {
                    *(void **)(target + 0x90) = param;
                    *(s32 *)(target + 0x68) = 0xe10;
                }
                break;
            }
        }
        break;
    }

    default:
        break;
    }

    return actor_base_dispatch(cmd, obj, param, (s32)extra);
}
