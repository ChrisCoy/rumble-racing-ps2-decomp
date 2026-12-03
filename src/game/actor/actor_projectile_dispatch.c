/* @orig func_00182B10 0x00182B10 */
#include "ps2types.h"

/* Forward declarations of callees */
extern u32 fx_spawn_impact_burst(void *, u32, f32, f32);
extern s32 actor_base_dispatch(u32 cmd, void *obj, void *arg3, s32 flag);
extern s32 car_apply_powerup_status(void *obj, s32 type, s32 amount, s32 flag);
extern u32 actor_projectile_init(void *, void *, u32);
extern u32 audio_play_3d_sfx(u32, void *, f32, f32);
extern u32 hud_show_banner(u8, u32, f32);

/* Global variables referenced through $gp */
extern void *D_001F21C0; /* 0xad0($gp) */
extern s32 D_001F22B8;   /* 0xbc8($gp) */
extern s32 D_001F2750[16][16]; /* 0x1060($gp) */
extern s32 D_001F27D0[];       /* 0x10e0($gp) */
extern u32 D_001EB7E0[][3];    /* -0x5f10($gp) */

/*
 * func_00182B10:
 * Message/event dispatcher for an entity/vehicle subsystem.
 * Handles state transitions, timers, sound/visual triggers,
 * and passes unhandled messages to func_0016D0A0.
 */
u32 actor_projectile_dispatch(u32 msg, void *self, void *sender, u32 param) {
    u8 *pSelf = (u8 *)self;
    u8 *pSender = (u8 *)sender;

    switch (msg & 0xFF) {
    case 1:
        return 0x110;

    case 2:
        return actor_projectile_init(self, sender, param);

    case 3:
        param = 0;
        break;

    case 5: {
        u8 *obj104 = *(u8 **)(pSelf + 0x104);
        if (obj104 != NULL) {
            *(u32 *)(obj104 + 0x68) |= 0x10000000;
        }
        u8 *obj108 = *(u8 **)(pSelf + 0x108);
        if (obj108 != NULL) {
            *(u32 *)(obj108 + 0x0C) |= 0x20000000;
        }
        param = 0;
        break;
    }

    case 6: {
        s32 timer = *(s32 *)(pSelf + 0xF0);
        if (timer > 0) {
            *(s32 *)(pSelf + 0xF0) = timer - (s32)pSender;
        }

        if (*(u8 *)(pSelf + 0xED) == 0) {
            f32 curVal = *(f32 *)(pSelf + 0x44);
            f32 targetVal = *(f32 *)(pSelf + 0xFC);
            if (curVal > targetVal) {
                f32 step = *(f32 *)(pSelf + 0x100) - ((f32)(s32)pSender * 0.0005f);
                *(f32 *)(pSelf + 0x100) = step;
                curVal += step;
                *(f32 *)(pSelf + 0x44) = curVal;
                if (curVal < targetVal) {
                    *(f32 *)(pSelf + 0x44) = targetVal;
                }

                /* Vector transform using VU0/COP2 macro */
                ps2_vmul_mat4x4_v4((f32 *)(pSelf + 0x50), (const f32 *)(pSelf + 0x10), (const f32 *)(*(const u8 **)(pSelf + 0x80) + 0x50));
            }
        } else {
            u8 *callbackObj = *(u8 **)(pSelf + 0xA8);
            if (callbackObj != NULL && (*(u32 *)(callbackObj + 0x1C) & 0x08000000) != 0) {
                *(u32 *)(pSelf + 0xD4) &= ~8;
                void (*fn)(void *) = *(void (**)(void *))(callbackObj + 4);
                fn(callbackObj);
                *(void **)(pSelf + 0xA8) = NULL;

                u8 *obj104 = *(u8 **)(pSelf + 0x104);
                if (obj104 != NULL) {
                    *(u32 *)(obj104 + 0x68) |= 0x10000000;
                }
                u8 *obj108 = *(u8 **)(pSelf + 0x108);
                if (obj108 != NULL) {
                    *(u32 *)(obj108 + 0x0C) |= 0x20000000;
                }
            }
        }
        break;
    }

    case 7: {
        if (*(s32 *)(pSelf + 0xF0) > 0 && pSender == *(u8 **)(pSelf + 0xF4)) {
            return 0;
        }
        u8 type = *(u8 *)(pSender + 0xC6);
        return (type == 1 || type == 7) ? 1 : 0;
    }

    case 8: {
        if (pSender == NULL) {
            return 0;
        }
        u8 senderType = *(u8 *)(pSender + 0xC6);
        if (senderType != 1 && senderType != 7) {
            return 0;
        }

        if ((*(u32 *)(pSender + 0x120) & 0x100) == 0) {
            if (*(s32 *)((u8 *)D_001F21C0 + 0x2C) == 0 &&
                (D_001F22B8 - *(s32 *)(pSelf + 0xF8) < 0x12C0)) {
                u8 *target = *(u8 **)(pSelf + 0xF4);
                if (target != NULL && *(u8 *)(target + 0xC6) == 1) {
                    u8 idx = **(u8 ***)(target + 0x158);
                    s32 *pCount = &D_001F27D0[idx];
                    if (*pCount < 16) {
                        D_001F2750[idx][*pCount] = *(s32 *)(pSelf + 0xF8);
                        *pCount += 1;
                    }
                }
            }

            u8 subType = *(u8 *)(pSelf + 0xEC);
            car_apply_powerup_status(pSender, subType, D_001EB7E0[subType][0], 0);

            if (*(u8 *)(pSender + 0xC6) == 1 && subType != 3) {
                u32 s0_val = 0xD;
                if (subType == 7) {
                    s0_val = 0x10;
                } else if (subType == 2) {
                    s0_val = 0xE;
                } else if (subType == 0) {
                    s0_val = 0xD;
                }
                u8 *ptr158 = *(u8 **)(pSender + 0x158);
                hud_show_banner( *ptr158, s0_val, 1.0f);
            }
        }

        if (*(u8 *)(pSelf + 0xEC) == 3) {
            struct {
                f32 x;
                f32 y;
                f32 z;
                f32 w;
            } vec;
            vec.x = *(f32 *)(pSelf + 0x40);
            vec.y = *(f32 *)(pSelf + 0x70);
            vec.z = *(f32 *)(pSelf + 0x48);
            vec.w = *(f32 *)(pSelf + 0x4C);

            u32 extra = 0;
            if (*(s32 *)(pSelf + 0xF0) > 0) {
                extra = *(u32 *)(pSelf + 0xF4);
            }
            fx_spawn_impact_burst( &vec, extra, 4.0f, 6.25f); /* 0x40800000, 0x40C80000 */
        }

        *(u16 *)(pSelf + 0xC4) = 0xFFFF;

        u8 mode = *(u8 *)(pSelf + 0xEC);
        u32 duration = 0;
        if (mode == 7 || mode == 0) {
            duration = 30;
        } else if (mode != 2) {
            duration = 0;
        }

        if (duration != 0) {
            audio_play_3d_sfx( duration, pSender + 0x40, 1.0f, 1.0f);
        }
        break;
    }

    case 10:
        return 0;

    default:
        break;
    }

    return actor_base_dispatch(msg, self, sender, param);   /* $a3 = $s1 = entry $a3, or 0 (cases 3/5) */
}
