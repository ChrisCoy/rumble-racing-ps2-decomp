/* @orig func_00181560 0x00181560 */
#include "ps2types.h"

extern s32 actor_base_dispatch(s32 a0, void *a1, void *a2, s32 a3);

/*
 * func_00181560
 * Calls func_0016D0A0 with command/arg 2, then initializes/copies
 * fields from the second parameter's pointed object into the first object.
 */
s32 actor_timebonus_init(u8 *target_obj, u8 *source_obj, s32 dispatch_op)
{
    u8 *src_ptr;

    actor_base_dispatch(2, target_obj, source_obj, dispatch_op);

    src_ptr = *(u8 **)(source_obj + 8);

    *(s8 *)(target_obj + 0xF4) = *(s8 *)(src_ptr + 0x28);
    *(u16 *)(target_obj + 0xF0) = *(u16 *)(src_ptr + 0x26);
    *(u32 *)(target_obj + 0xEC) = 0;
    *(u32 *)(target_obj + 0xF8) = 0;
    *(s16 *)(target_obj + 0xF2) = *(s16 *)(target_obj + 0xCC);

    return 0;
}
