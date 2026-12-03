/* @orig func_0016C5F0 0x0016C5F0 */
#include "ps2types.h"
#include "game/actor.h"

extern void script_eval(u32 script, u32 cond, s32 a2, Actor *actor); /* func_00126AD0 */
extern void audio_3d_channel_stop(s16 aux_id); /* func_001ADAF0 */

/**
 * actor_destroy - mark a live Actor dead (id = 0) after running its destroy script and aux cleanup.
 *
 * 5 callers.
 * @orig func_0016C5F0
 */
void actor_destroy(Actor *actor)
{
    u32 flags;

    if (actor->id != 0) {
        flags = actor->flags;
        if ((flags & 0x20000000) == 0) {
            u32 script = actor->on_destroy_script;
            if (script != 0) {
                u32 cond = ((flags & 0x10000000) != 0) ? 0 : 1;
                script_eval(script, cond, -1, actor);
            }
        }

        flags = actor->flags;
        if ((flags & 0x01000000) != 0) {
            s16 aux_id = actor->aux_id;
            audio_3d_channel_stop(aux_id);
        }

        actor->id = 0;
    }
}
