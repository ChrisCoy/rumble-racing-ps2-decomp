/* @orig func_001BDB50 0x001BDB50 */
#include "ps2types.h"

extern void actor_prop_trigger_by_id(s32 id); /* func_001BDAD0 */

/**
 * Broadcast handler for prop actors: when `msg_code` is 0x7F, forwards `id`
 * to actor_prop_trigger_by_id.
 *
 * @orig func_001BDB50
 */
void actor_prop_on_broadcast(s32 id, s32 msg_code)
{
    if (msg_code == 0x7F) {
        actor_prop_trigger_by_id(id);
    }
}
