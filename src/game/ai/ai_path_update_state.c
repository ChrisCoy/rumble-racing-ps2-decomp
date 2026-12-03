#include "ps2types.h"

extern void ai_path_handle_inbox(void *car);
extern u32 ai_vehicle_update_path(void *car, void *ctx);
extern u32 ai_vehicle_step_height(void *car, void *ctx);

/*
 * ai_path_update_state (@orig func_0017D810)
 *
 * Steps an AI car's path-following state machine: runs recovery/update hook
 * when car[0xB8] is set, then dispatches to func_0017D620 if override flags
 * (0x20 | 0x08) and timer (> 0) are active, otherwise func_0017CC60.
 */
u32 ai_path_update_state(void *car, void *ctx)
{
    u8 *base = (u8 *)car;
    u8 *path = base + 0xf0;
    u32 flags;

    if (base[0xb8] != 0) {
        ai_path_handle_inbox(car);
    }

    flags = *(u32 *)(path + 0x64);
    if ((flags & 0x20) || (flags & 0x8)) {
        f32 timer = *(f32 *)(path + 0x38);
        if (timer > 0.0f) {
            return (u8)ai_vehicle_step_height(car, ctx);
        }
        return 0;
    }

    return ai_vehicle_update_path(car, ctx);
}
