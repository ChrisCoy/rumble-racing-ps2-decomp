/* @orig func_001264B0 0x001264B0 */
#include "ps2types.h"

typedef struct VagmChunk {
    u8 pad_00[0x14];
    u16 max_block;        /* 0x14 */
    u16 block_num;        /* 0x16 */
} VagmChunk;

typedef struct StreamBlockIndexSlot {
    u32 block_index;      /* +0x28 of StreamSlot (D_001EF9E0 + 0x28 = D_001EFA08) */
    u8 pad[0xD4];
} StreamBlockIndexSlot;

extern u8 D_001EF64C;                     /* music ring flush lock */
extern s32 D_001EF884;                    /* music ring read index */
extern VagmChunk *D_001EF780[64];         /* VAGM music ring B */
extern u32 D_001EF76C;                    /* next music block index */
extern s32 D_001EF9DC;                    /* active stream slot index */
extern StreamBlockIndexSlot D_001EFA08[]; /* StreamSlot[i].block_index */

/**
 * stream_music_ring_pop - pop the next queued VAGM music chunk from D_001EF780[64].
 *
 * Advances D_001EF76C (wrapping to stream->block_index at chunk->max_block) and advances the
 * circular read index D_001EF884 mod 64. Returns NULL if locked or empty.
 * Caller: audio_submit_music_chunk.
 * @orig func_001264B0
 */
VagmChunk *stream_music_ring_pop(void) {
    VagmChunk *chunk;
    s32 index;

    if (D_001EF64C == 1) {
        return NULL;
    }

    index = D_001EF884;
    chunk = D_001EF780[index];
    if (chunk == NULL) {
        return NULL;
    }

    D_001EF76C = chunk->block_num + 1;
    if (D_001EF76C >= chunk->max_block) {
        D_001EF76C = D_001EFA08[D_001EF9DC].block_index;
    }

    D_001EF780[index] = NULL;
    index++;
    if (index >= 0x40) {
        index = 0;
    }
    D_001EF884 = index;

    return chunk;
}
