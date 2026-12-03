/* @orig func_001BD3C0 0x001BD3C0 */
#include "ps2types.h"

extern void actor_base_dispatch(s32 a0, void *a1, void *a2, void *a3);

/*
 * func_001BD3C0:
 * Initializes/updates object fields based on data loaded from a secondary structure.
 * Calls func_0016D0A0 with mode 2, scales fixed-point / float values, copies metadata
 * bytes and halfword, sets flags, and updates duration fields.
 */
u32 actor_trigger_init(u8 *obj, u8 *src_wrapper, void *arg3)
{
    u8 *src;
    f32 fval;
    f32 scaled;

    actor_base_dispatch(2, obj, src_wrapper, arg3);

    src = *(u8 **)(src_wrapper + 8);

    *(f32 *)(obj + 0x74) = (f32)(*(s32 *)(src + 0x24)) * (1.0f / 65536.0f);

    *(u8 *)(obj + 0xED) = *(u8 *)(src + 0x29);
    *(s16 *)(obj + 0xEE) = *(s16 *)(src + 0x2A);
    *(u8 *)(obj + 0xEC) = *(u8 *)(src + 0x28);

    *(s32 *)(obj + 0xF0) = 0x14;

    fval = *(f32 *)(src + 0x2C);
    scaled = fval * 1200.0f;
    *(s32 *)(obj + 0xF4) = (s32)scaled;

    *(u32 *)(obj + 0xD4) |= 0x02000000;
    return 0;
}
