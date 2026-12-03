#include "ps2types.h"

extern void fx_emitter_enable_by_id(s32 actor_id); /* func_00134300 */

/* Actor broadcast hook: enables the FX emitter for `actor_id` when event == 0x66. */
void fx_emitter_on_actor_msg(s32 actor_id, s32 event)
{
    if (event == 0x66) {
        fx_emitter_enable_by_id(actor_id);
    }
}
