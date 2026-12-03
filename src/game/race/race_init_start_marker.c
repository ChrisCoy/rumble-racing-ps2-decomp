#include "ps2types.h"

#define RES_FOURCC_tACT 0x74414354

struct ResChunkHandle {
    u8 *base;      /* 0x00 */
    u8 pad[0x1c];
    u32 type;      /* 0x20 */
    u32 size;      /* 0x24 */
};

extern u8 *res_chunk_data(u8 *base, u32 size, u32 tag, u32 type);       /* func_001279B0 */
extern f32 track_query_ground(u32 poly_out, void *pos, void *norm_out); /* func_00162670 */
extern u32 track_curve_find_nearest_flag(void *pos, u32 *out_val);      /* func_00163C50 */
extern void heap_free(struct ResChunkHandle *handle);                   /* func_00121230 */

extern f32 D_001F27E0; /* start marker X */
extern f32 D_001F27E4; /* start marker Y */
extern f32 D_001F27E8; /* start marker Z */
extern u32 D_001F27D8; /* nearest track curve index */

/*
 * race_init_start_marker (@orig func_0017B9F0)
 *
 * Extracts the 'tACT' start/finish marker XZ position, snaps Y to the track
 * surface via track_query_ground, caches the nearest curve flag index in
 * D_001F27D8, and frees the chunk handle.
 */
void race_init_start_marker(struct ResChunkHandle *handle)
{
    u8 *res;

    res = res_chunk_data(handle->base, handle->size, RES_FOURCC_tACT, handle->type);

    D_001F27E0 = *(f32 *)(res + 4);
    D_001F27E4 = 0.0f;
    D_001F27E8 = *(f32 *)(res + 0xc);

    D_001F27E4 = track_query_ground(0, &D_001F27E0, NULL);
    D_001F27D8 = track_curve_find_nearest_flag(&D_001F27E0, NULL);

    heap_free(handle);
}
