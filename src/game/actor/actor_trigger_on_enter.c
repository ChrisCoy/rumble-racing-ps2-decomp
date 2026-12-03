/* @orig func_001BD580 0x001BD580 */
#include "ps2types.h"

extern void actor_destroy(void *actor);
extern void script_eval(void *code, s32 a1, u32 tag_id, void *actor);

/* Handles an actor entering a trigger zone: resets cooldown, optionally destroys target/self, or runs on_hit_script. */
u32 actor_trigger_on_enter(u8 *trigger, u8 *other)
{
    *(u32 *)(trigger + 0xf0) = *(u32 *)(trigger + 0xf4);

    if (trigger[0xec] & 1) {
        *(u32 *)(other + 0xd4) |= 0x10000000;
        actor_destroy(other);
    }

    if (!(trigger[0xec] & 2)) {
        actor_destroy(trigger);
    } else {
        void *script = *(void **)(trigger + 0xdc);
        if (script != NULL) {
            u16 tag_id = *(u16 *)(other + 0xc0);
            script_eval(script, 0, (u32)(tag_id & 0x7fff), trigger);
        }
    }

    return 0;
}
