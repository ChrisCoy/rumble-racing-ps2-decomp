/* @orig func_0016BD60 0x0016BD60 */
#include "ps2types.h"
#include "game/actor.h"

extern u8 *D_001F25F8;

typedef void (*ActorDispatchFn)(u32 op, u8 *actor, u32 arg1, u32 arg2);

/* Invokes class_fn(op, actor, arg1, arg2) on every live actor (id > 0) in the global list. */
void actor_dispatch_all(u32 op, u32 arg1, u32 arg2)
{
    u8 *cur = D_001F25F8;
    while (cur != NULL) {
        if (*(s32 *)(cur + 0xb0) > 0) {
            ActorDispatchFn fn = *(ActorDispatchFn *)(cur + 0xac);
            fn(op, cur, arg1, arg2);
        }
        cur = *(u8 **)(cur + 0xa0);
    }
}
