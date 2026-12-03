/* @orig func_0016D300 0x0016D300 */
#include "ps2types.h"

extern s32 actor_base_dispatch(u32 cmd, void *obj, void *arg3);
extern u32 actor_car_dispatch(u32 msg, u8 *obj, u32 arg2, u32 arg3);
extern u32 actor_prop_dispatch(u32 event, u8 *obj, u32 arg2, u32 arg3);
extern s32 actor_ai_car_dispatch(s32 cmd, u8 *obj, u8 *param, void *extra);
extern u32 actor_traffic_dispatch(u32 cmd, u8 *obj, u32 a2, u32 a3);
extern s32 actor_pickup_dispatch(s32 a0, s32 a1, s32 a2, s32 a3);
extern void func_001817D0(void);
extern u32 actor_trigger_dispatch(u32 cmd, u8 *obj, s32 step, u32 extra);
extern u32 actor_projectile_dispatch(u32 msg, void *self, void *sender, u32 param);
extern u32 actor_hazard_dispatch(u32 cmd, void *arg1, void *arg2, void *arg3);
extern s32 actor_static_dispatch(u32 op, void *param_2, void *param_3, s32 param_4);

/*
 * Returns the message handler for an object class id (0-11), NULL otherwise.
 * Case mapping read from the jump table at 0x001E8460 in the ELF.
 */
void *actor_class_handler(u32 id)
{
    /* 0016D300: andi $v0, $a0, 0xff — widen param from u8 so dirty upper bits are masked */
    switch (id & 0xff) {
    case 0:  return (void *)actor_base_dispatch;
    case 1:  return (void *)actor_car_dispatch;
    case 2:  return (void *)actor_prop_dispatch;
    case 3:  return (void *)actor_traffic_dispatch;
    case 5:  return (void *)actor_projectile_dispatch;
    case 6:  return (void *)actor_trigger_dispatch;
    case 7:  return (void *)actor_ai_car_dispatch;
    case 8:  return (void *)actor_pickup_dispatch;
    case 9:  return (void *)actor_hazard_dispatch;
    case 10: return (void *)actor_static_dispatch;
    case 11: return (void *)func_001817D0;
    default: return NULL;        /* 4 and >= 12 */
    }
}
