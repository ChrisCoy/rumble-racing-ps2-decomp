/* @orig func_0017F500 0x0017F500 */
#include "ps2types.h"

/* Extern declarations for callees */
extern void car_powerup_spawn_projectile(void *obj, s32 mode, s32 time);
/* EABI: f12=scale, a0=sub_obj, a1=mode (pass-through), a2=sfx_id. Kinds FIII as in the callee
 * definition (whose a0/a1 parameter names are swapped: original uses a0 as the object). */
extern void car_powerup_trigger_fx(f32 scale, void *sub_obj, s32 mode, s32 sfx_id);
extern void car_powerup_spawn_hazard(u8 *obj);
extern void car_powerup_dispatch_effect(void *obj, s32 val);
extern void car_powerup_launch_object(f32 ratio, void *sub_obj);
extern s32 car_apply_powerup_status(void *obj, s32 type, s32 amount, s32 flag);
extern void audio_play_3d_sfx(u32 id, void *ctx, f32 vol1, f32 vol2);

/* Extern declarations for global data */
extern u32 D_001EB7E0[];
extern u32 D_001F2824[];

/**
 * func_0017F500
 * Handles sound effect and audio event triggering based on mode/type.
 */
void car_powerup_activate(void *obj, s32 mode, s32 flag, s32 time) {
    s32 s0 = -1;
    f32 f20 = 1.0f;
    u8 *pObj = (u8 *)obj;

    switch (mode) {
    case 0:
    case 2:
    case 3:
    case 7:
        f20 = 2.0f;
        s0 = 0x121;
        if (flag == 0) {
            if (pObj[0xc6] == 1) {
                u8 *p158 = *(u8 **)(pObj + 0x158);
                u32 idx = p158[0];
                u32 mask = *(u32 *)(p158 + 0xc);
                u32 table_val = *(u32 *)((u8 *)D_001F2824 + (idx * 13) * 4);

                time = 3000;
                if ((mask & table_val) != 0) {
                    time = 0;
                }
            }

            if (time < 600) {
                car_powerup_spawn_projectile(obj, mode, time);
            } else {
                s32 sfx_id;
                f32 ratio = ((f32)time - 600.0f) / 3000.0f;

                if (mode == 2) {
                    sfx_id = 0x1391;
                } else if (mode == 3) {
                    sfx_id = 0x1392;
                } else if (mode == 7) {
                    sfx_id = 0x138e;
                } else {
                    sfx_id = 0x138d;
                }

                car_powerup_trigger_fx(ratio * 2.0f, *(void **)(pObj + 0xa8), mode, sfx_id);
            }
            break;
        }
        goto default_path;

    case 5:
        if (pObj[0xc6] == 1) {
            u8 *p158 = *(u8 **)(pObj + 0x158);
            u32 idx = p158[0];
            u32 mask = *(u32 *)(p158 + 0xc);
            u32 table_val = *(u32 *)((u8 *)D_001F2824 + (idx * 13) * 4);

            time = 3000;
            if ((mask & table_val) != 0) {
                time = 0;
            }
        }

        if (time < 600) {
            car_powerup_launch_object( 0.0f, *(void **)(pObj + 0xa8));
        } else {
            f32 ratio = ((f32)time - 600.0f) / 3000.0f;
            car_powerup_launch_object( ratio, *(void **)(pObj + 0xa8));
        }
        f20 = 2.0f;
        s0 = 0x121;
        break;

    case 9:
        car_powerup_dispatch_effect(obj, 9);
        s0 = 0x124;
        break;

    case 11:
        car_powerup_spawn_hazard(pObj);
        break;

    default:
    default_path:
        if (pObj[0x136] < 4) {
            u32 param = *(u32 *)((u8 *)D_001EB7E0 + mode * 12);
            car_apply_powerup_status(obj, mode, (s32)param, 0);
        }
        break;
    }

    if (s0 > 0) {
        audio_play_3d_sfx((u32)(s0 & 0xffff), pObj + 0x40, 1.0f, f20);
    }
}
