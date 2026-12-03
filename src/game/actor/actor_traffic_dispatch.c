/* @orig func_0017E7E0 0x0017E7E0 */
#include "ps2types.h"

/* Forward declaration / external prototypes */
extern u32 actor_base_dispatch(u32 a0, void *obj, u32 a2, u32 a3); /* func_0016D0A0 */
extern void actor_traffic_init(void *arg0, u8 *arg1, u8 *arg2, s32 arg3); /* func_0017E170 */
extern void actor_traffic_on_collide(u32 a0, void *obj, u32 a2, u32 a3); /* func_0017E330 */
extern void actor_traffic_update(u32 unused, u8 *obj, s32 delta_time); /* func_0017E510 */
extern void actor_traffic_trigger_tumble(u8 *obj); /* func_0017E750 */

/**
 * func_0017E7E0 - Handles message/event dispatch for an object.
 * Checks event type (cmd & 0xff), calls appropriate handlers, and optionally
 * triggers func_0017E750 under certain state conditions.
 */
u32 actor_traffic_dispatch(u32 cmd, u8 *obj, u32 a2, u32 a3) {
    u32 type = cmd & 0xff;

    switch (type) {
        case 6:
            actor_traffic_update(cmd, obj, (s32)a2);
            return actor_base_dispatch(cmd, obj, a2, a3);

        case 8:
            if (obj[0xc6] == 3 && obj[0x1b0] == 1) {
                return 0;
            }
            actor_traffic_on_collide(cmd, obj, a2, a3);
            break;

        case 10:
            if (obj[0xc6] == 3 && obj[0x1b0] == 1) {
                return 0;
            }
            actor_base_dispatch(cmd, obj, a2, a3);
            break;

        case 2:
            actor_traffic_init((void *)cmd, obj, (u8 *)a2, (s32)a3);   /* a0-a3 straight through */
            return 0;

        case 1:
            return 0x1c0;

        default:
            return actor_base_dispatch(cmd, obj, a2, a3);
    }

    if ((*(u32 *)(obj + 0x154) & 0x1000) != 0) {
        if (*(s16 *)(obj + 0xc4) < 0) {
            if (*(f32 *)(obj + 0x128) > 0.0f) {
                actor_traffic_trigger_tumble(obj);
            }
        }
    }

    return 0;
}
