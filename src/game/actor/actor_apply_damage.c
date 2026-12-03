/* @orig func_0016CE10 0x0016CE10 */
#include "ps2types.h"
#include "game/actor.h"

extern void phys_pairs_push(void *dst_phys, void *src_phys); /* func_00152D30 */
extern void script_eval(s32 script, s32 is_killed, s32 src_tag, s32 actor); /* func_00126AD0 */

/**
 * actor_apply_damage - apply impact/damage from `source` to `actor`, reducing actor->hp (+0xC4).
 *
 * Sets hit flag (0x08000000) and invokes actor->on_hit_script (+0xDC) when damage > 0.
 * Caller: actor_base_dispatch.
 * @orig func_0016CE10
 */
s32 actor_apply_damage(s32 op, Actor *actor, void *source, s32 notify_phys) {
    s16 amount;
    u32 src_tag;

    if (source != NULL && notify_phys == 1) {
        phys_pairs_push(actor->physics_obj, ((Actor *)source)->physics_obj);
    }

    if ((actor->flags & 4) == 0) {
        if ((u8)op == 10) {
            src_tag = *(u32 *)source;
            amount = *(s16 *)((u8 *)source + 4);
        } else if (source != NULL) {
            src_tag = ((Actor *)source)->tag_id;
            amount = ((Actor *)source)->damage;
        } else {
            src_tag = 0;
            amount = 0;
        }

        if (amount > 0) {
            actor->flags |= 0x08000000;
            actor->hp -= amount;
            if (actor->on_hit_script != 0) {
                s32 is_killed = actor->hp < 0;
                script_eval((s32)actor->on_hit_script, is_killed, (s32)(src_tag & 0x7FFF), (s32)actor);
            }
        }
    }

    return 0;
}
