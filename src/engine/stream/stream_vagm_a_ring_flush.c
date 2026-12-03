/* @orig func_00126730 0x00126730 */
#include "ps2types.h"

extern u8 D_001EF768;      /* VAGM ring A state */
extern u8 D_001EF64D;      /* VAGM ring A flush lock */
extern s32 D_001EF764;     /* VAGM ring A read index */
extern s32 D_001EF660[];   /* VAGM ring A (64 entries) */
extern void stream_chunk_release_enqueue(u32 chunk); /* func_001267C0 */

/**
 * stream_vagm_a_ring_flush - drain all queued chunks in VAGM ring A (D_001EF660[64]) to the release ring.
 *
 * Caller: stream_vagm_a_stop.
 * @orig func_00126730
 */
void stream_vagm_a_ring_flush(void)
{
    if (D_001EF768 != 0) {
        D_001EF64D = 1;
        while (D_001EF660[D_001EF764] != 0) {
            stream_chunk_release_enqueue(D_001EF660[D_001EF764]);
            D_001EF660[D_001EF764] = 0;
            D_001EF764++;
            if (D_001EF764 >= 0x40) {
                D_001EF764 = 0;
            }
        }
        D_001EF64D = 0;
    }
}
