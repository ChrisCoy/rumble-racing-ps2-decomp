/* @orig func_0017E330 0x0017E330 */
#include "ps2types.h"

/* Forward declarations */
extern void actor_traffic_spawn_body(void *obj);
extern s32 actor_base_dispatch(u32 cmd, void *obj, void *arg3, s32 flag);

/*
 * func_0017E330
 * Address: 0x0017E330
 *
 * Handles vehicle collision / draft / interaction state updates between objects,
 * adjusting velocities/timers and potentially delegating to func_0016D0A0.
 */
void actor_traffic_on_collide(void *arg0, void *arg1, void *arg2, void *arg3) {
    u8 *obj1 = (u8 *)arg1;
    u8 *obj2 = (u8 *)arg2;
    u32 flags;

    if (*(s32 *)(obj1 + 0xa8) == 0) {
        if (*(s16 *)(obj1 + 0xc4) >= 0 || (*(u32 *)(obj1 + 0xd4) & 4) != 0) {
            actor_traffic_spawn_body(arg1);
        }
    }

    *(f32 *)(obj1 + 0x1b4) = 2.0f; // 0x40000000

    flags = *(u32 *)(obj1 + 0x154);
    if (((flags >> 30) & 3) == 1) {
        *(s16 *)(obj1 + 0xc4) = -1;
    }

    if ((flags & 4) == 0) {
        if ((*(u32 *)(obj2 + 0xd4) & 0x80000000) != 0) {
            if ((flags & 0x20) == 0 && *(s32 *)(obj2 + 0x158) >= 0) {
                u8 *donor = obj2;
                u8 *recv = obj1;
                s16 sec1 = *(s16 *)(obj1 + 0x15c);
                s16 sec2 = *(s16 *)(obj2 + 0x15c);

                if (sec2 == sec1) {
                    f32 diff2 = *(f32 *)(obj2 + 0x118) - *(f32 *)(obj2 + 0x114);
                    f32 diff1 = *(f32 *)(obj1 + 0x118) - *(f32 *)(obj1 + 0x114);
                    if (diff2 < diff1) {
                        donor = obj1;
                        recv = obj2;
                    }
                } else if (*(s16 *)(obj2 + 0x160) == sec1) {
                    donor = obj1;
                    recv = obj2;
                }

                s16 donorSec = *(s16 *)(donor + 0x15c);
                s16 recvSec = *(s16 *)(recv + 0x15c);

                if (donorSec == recvSec || *(s16 *)(recv + 0x160) == donorSec) {
                    f32 valR = *(f32 *)(recv + 0xd8) + *(f32 *)(donor + 0xd8) * 0.5f;
                    f32 maxR = *(f32 *)(recv + 0x13c) * 2.0f;

                    *(f32 *)(recv + 0xd8) = valR;
                    if (valR > maxR) {
                        *(f32 *)(recv + 0xd8) = maxR;
                    }

                    *(s32 *)(recv + 0x158) = -0x4b0;
                    *(f32 *)(donor + 0xd8) = *(f32 *)(donor + 0xd8) * 0.5f;
                    *(s32 *)(donor + 0x158) = 0x4b0;
                }
            }

            if ((flags & 0x40) == 0) {
                return;
            }
        }
    }

    actor_base_dispatch((u32)arg0, (void *)arg1, (void *)arg2, (s32)arg3);   /* entry $a3 kept in $s0 (0x17E354) */
}
