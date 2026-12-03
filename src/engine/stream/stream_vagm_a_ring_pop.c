/* @orig func_001266D0 0x001266D0 */
#include "ps2types.h"

extern u8 D_001EF64D;      /* VAGM ring A flush lock */
extern s32 D_001EF764;     /* VAGM ring A read index */
extern s32 D_001EF660[];   /* VAGM ring A (64 entries) */

/**
 * stream_vagm_a_ring_pop - pop the next queued chunk from VAGM ring A (D_001EF660[64]).
 *
 * Returns NULL if locked or empty. Caller: func_001ACB30.
 * @orig func_001266D0
 */
void *stream_vagm_a_ring_pop(void) {
    s32 index;
    void *chunk;

    if (D_001EF64D == 1) {
        return NULL;
    }

    index = D_001EF764;
    chunk = (void *)D_001EF660[index];
    if (chunk == NULL) {
        return NULL;
    }

    D_001EF660[index] = 0;
    index = D_001EF764 + 1;
    D_001EF764 = index;
    if (index >= 64) {
        D_001EF764 = 0;
    }

    return chunk;
}
