/* @orig func_0016BBE0 0x0016BBE0 */
#include "ps2types.h"

typedef struct PoolNode PoolNode;
typedef struct ActorPool ActorPool;

extern void pool_push(ActorPool *pool, PoolNode *node); /* func_00121760 */
extern void heap_free(u32 ptr); /* func_00121230 */

extern ActorPool *D_00000D70; /* small actor pool (D_001F2460) */
extern ActorPool *D_00000D6C; /* medium actor pool (D_001F245C) */

/**
 * actor_pool_free - return an actor pointer to its pool via pool_push if inside pool bounds, else heap_free.
 *
 * Caller: func_0016C2C0.
 * @orig func_0016BBE0
 */
void actor_pool_free(u32 actor) {
    ActorPool *pool;

    pool = D_00000D70;
    if ((u32)pool < actor && actor < *(u32 *)((u8 *)pool + 4)) {
        pool_push(pool, (PoolNode *)actor);
        return;
    }

    pool = D_00000D6C;
    if ((u32)pool < actor && actor < *(u32 *)((u8 *)pool + 4)) {
        pool_push(pool, (PoolNode *)actor);
        return;
    }

    heap_free(actor);
}
