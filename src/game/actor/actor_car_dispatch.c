/* @orig func_0017AC60 0x0017AC60 */
#include "ps2types.h"

/*
 * func_0017AC60
 *
 * Message / command handler dispatching on (msg & 0xFF).
 * Handles messages 1..6, passing through any unhandled message
 * to func_0016D0A0.
 */

/* Callees */
extern u32  heap_free(u32 arg0); /* func_00121230 */
extern void car_submit_visual_mesh(u32 arg0); /* func_001398D0 */
extern s32  cam_director_is_car_visible(u8 arg0, u32 arg1); /* func_0015DAA0 */
extern void track_light_grid_sample(void *arg0, u32 arg1, u32 arg2); /* func_00160290 */
extern u32  actor_base_dispatch(u32 msg, void *obj, u32 arg2, u32 arg3); /* func_0016D0A0 */
extern void actor_player_car_init(void *obj, u32 arg1); /* func_0017A680 */

/* Globals accessed via gp */
extern s32 D_001F21D0; /* 0xae0($gp) */
extern void *g_scene_mgr; /* -0x6648($gp) */
extern u8 D_001F21B8[]; /* 0xac8($gp) */
extern u8 D_001F21BC[]; /* 0xacc($gp) */

u32 actor_car_dispatch(u32 msg, u8 *obj, u32 arg2, u32 arg3)
{
    u32 cmd = msg & 0xff;
    /* $s1 as in the original, live across 001398D0: 0013DBE0 spills it and 00168580 copies that uninitialised slot to the
     * draw packets (tree 00166480). */
    register u32 rs1 __asm__("$17") = arg2;

    if (cmd == 5) {
        heap_free(*(u32 *)(obj + 0x84));
        if (*(u8 **)(obj + 0x158) != NULL) {
            heap_free((u32)*(u8 **)(obj + 0x158));
            *(u32 *)(obj + 0x158) = 0;
        }
    } else if (cmd == 6) {
        return 0;
    } else if (cmd == 3) {
        s32 gp_ae0 = D_001F21D0;
        u8 *ptr158 = *(u8 **)(obj + 0x158);

        if (gp_ae0 == 2) {
            u8 **gpptr = (u8 **)g_scene_mgr;
            u32 val1194 = *(u32 *)(gpptr[1] + 0x1194);
            u32 b158 = *ptr158;

            if (b158 == val1194) {
                if (D_001F21B8[b158] != 0) {
                    return 0;
                }
                if (D_001F21BC[b158] != 0) {
                    return 0;
                }
            }
        }

        if (gp_ae0 == 1) {
            u8 b158 = *ptr158;
            if (D_001F21B8[b158] != 0) {
                return 0;
            }
            u8 **gpptr = (u8 **)g_scene_mgr;
            u32 val1194 = *(u32 *)(gpptr[1] + 0x1194);
            if (D_001F21BC[val1194] != 0) {
                return 0;
            }
        }

        if (cam_director_is_car_visible(*ptr158, *(u32 *)(obj + 0xa8)) == 0) {
            u8 **gpptr = (u8 **)g_scene_mgr;
            u32 val1194 = *(u32 *)(gpptr[1] + 0x1194);
            if (*ptr158 == val1194) {
                return 0;
            }
        }

        __asm__ volatile("" : "+r"(rs1));
        track_light_grid_sample(obj + 0x10, *(u32 *)(obj + 0xb4), *(u32 *)(obj + 0xec) + 0x270);
        car_submit_visual_mesh(*(u32 *)(obj + 0xec));
        __asm__ volatile("" :: "r"(rs1));   /* still in $s1 */
        return 0;
    } else if (cmd == 2) {
        actor_player_car_init(obj, arg2);
        return 0;
    } else if (cmd == 1) {
        return 0x160;
    }

    return actor_base_dispatch(msg, obj, arg2, arg3);
}
