/* @orig func_00126560 0x00126560 */
#include "ps2types.h"

extern u8 D_001EF774;          /* VAGM music ring state */
extern u8 D_001EF64C;          /* music ring flush lock */
extern s32 D_001EF884;         /* music ring read index */
extern s32 D_001EF780[64];     /* VAGM music ring B */
extern void stream_chunk_release_enqueue(u32 chunk); /* func_001267C0 */

/**
 * stream_music_ring_flush - drain all queued VAGM music chunks in D_001EF780[64] to the release ring.
 *
 * 3 callers (func_00125620, func_00125870, stream_music_stop).
 * @orig func_00126560
 */
void stream_music_ring_flush(void) {
    if (D_001EF774 != 0) {
        D_001EF64C = 1;
        while (D_001EF780[D_001EF884] != 0) {
            stream_chunk_release_enqueue(D_001EF780[D_001EF884]);
            D_001EF780[D_001EF884] = 0;
            D_001EF884++;
            if (D_001EF884 >= 0x40) {
                D_001EF884 = 0;
            }
        }
        D_001EF64C = 0;
    }
}
