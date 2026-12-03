/* @orig func_00127770 0x00127770 */
#include "ps2types.h"

typedef struct SpawnerDesc {
    u8  _pad_00[0x18];
    s16 remaining;      /* 0x18 */
    s16 active_count;   /* 0x1A */
    s32 cond_code;      /* 0x1C */
    s32 on_spawn_code;  /* 0x20 */
    u8  actor_tmpl[1];  /* 0x24 */
} SpawnerDesc;

typedef struct SpawnerNode {
    u8           _pad_00[4];
    SpawnerDesc *desc; /* 0x04 */
} SpawnerNode;

extern s32 script_eval(s32 code, s32 a1, s32 a2, void *actor);
extern void *actor_create_flagged(void *tmpl);

/* Evaluates a spawner's condition script and, if true, spawns an actor and runs its on-spawn script. */
void spawner_trigger_spawn(SpawnerNode *spawner)
{
    SpawnerDesc *desc = spawner->desc;
    if (script_eval(desc->cond_code, 0, -1, 0) != 0) {
        if (desc->remaining > 0) {
            desc->remaining--;
        }
        desc->active_count++;
        script_eval(desc->on_spawn_code, 0, -1, actor_create_flagged(&desc->actor_tmpl));
    }
}
