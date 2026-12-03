/* @orig func_0016BB60 0x0016BB60 */
#include "ps2types.h"

typedef struct ActorPool {
    u8 pad[10];
    u16 count;            /* 0x0A */
} ActorPool;

extern ActorPool *D_001F2460; /* 0xd70($gp): small actor pool (< 0x190 bytes) */
extern ActorPool *D_001F245C; /* 0xd6c($gp): medium actor pool (< 0x210 bytes) */

extern void *pool_pop(ActorPool *pool); /* func_00121730 */
extern void *heap_alloc(s32 size, s32 mode, s32 align); /* func_00120E60 */

/**
 * actor_pool_alloc - allocate an actor from the small (<0x190) or medium (<0x210) pool, else heap_alloc.
 *
 * 2 callers (actor_create, actor_create_flagged).
 * @orig func_0016BB60
 */
void *actor_pool_alloc(s32 size) {
    if (size < 0x190) {
        ActorPool *pool = D_001F2460;
        if (pool->count > 0) {
            return pool_pop(pool);
        }
    }
    if (size < 0x210) {
        ActorPool *pool = D_001F245C;
        if (pool->count > 0) {
            return pool_pop(pool);
        }
    }
    return heap_alloc(size, 1, 0x10);
}
