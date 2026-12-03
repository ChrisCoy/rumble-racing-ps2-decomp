/* @orig func_00127720 0x00127720 */
#include "ps2types.h"

extern u32 *D_001f0188; /* actor spawner list */

/* Decrements active_count (+0x1A) on every spawner whose template tag matches actor->tag_id (+0xC0). */
void spawner_on_actor_destroyed(void *actor) {
    u16 tag_id = *(u16 *)((u8 *)actor + 0xc0);
    u32 *list = D_001f0188;
    s32 count = (s32)list[0];
    u32 *slot = list + 1;

    while (count > 0) {
        u32 *spawner = (u32 *)*slot;
        u32 *desc = (u32 *)spawner[1];
        u32 *tmpl = (u32 *)desc[11];
        if (tmpl[0] == tag_id) {
            *(s16 *)((u8 *)desc + 0x1a) -= 1;
        }
        slot++;
        count--;
    }
}
