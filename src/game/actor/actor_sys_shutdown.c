/* @orig func_0016BCD0 0x0016BCD0 */
#include "ps2types.h"
#include "game/actor.h"

extern Actor *D_001F25F8;
extern s32 D_001F22A0;
extern s32 D_001F25F0;
extern s32 D_001F22A4;
extern void *D_001F2460; /* actor pool A */
extern void *D_001F245C; /* actor pool B */

extern void actor_destroy(u8 *actor);
extern void actor_sweep_destroyed(void);
extern void freelist_pool_destroy(void *pool);

/* Destroys all live actors, flushes the dead list, resets counters, and frees both actor pools. */
void actor_sys_shutdown(void) {
    Actor *curr = D_001F25F8;

    while (curr != NULL) {
        if (curr->id != 0) {
            curr->flags |= 0x10000000;
            actor_destroy((u8 *)curr);
        }
        curr = curr->next;
    }

    actor_sweep_destroyed();
    actor_sweep_destroyed();

    D_001F22A0 = 0;
    D_001F25F0 = 0;
    D_001F22A4 = 0;

    freelist_pool_destroy(D_001F2460);
    freelist_pool_destroy(D_001F245C);
}
