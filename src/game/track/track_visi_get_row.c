#include "ps2types.h"

struct TrackVisiTable {
    u8 pad_00[0x10];
    u8 row_stride;  /* 0x10 */
    u8 pad_11[0x0B];
    u32 data_base;  /* 0x1C */
};

extern struct TrackVisiTable *D_000007CC;

/*
 * track_visi_get_row (@orig func_00160D70)
 *
 * Returns the address of visibility sector row `sector_idx` inside the loaded
 * 'Visi' chunk, or 0 if no visibility table is loaded.
 */
u32 track_visi_get_row(s32 sector_idx)
{
    struct TrackVisiTable *visi = D_000007CC;
    if (visi == 0) {
        return 0;
    }
    return visi->data_base + (u32)visi->row_stride * sector_idx + 0x10;
}
