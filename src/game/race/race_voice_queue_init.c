/* @orig func_00164AA0 0x00164AA0 */
#include "ps2types.h"

/*
 * Struct representing the GP-relative state layout:
 * 0x0a60: s32
 * 0x0a6c: s32
 * 0x0a70: array of indices/bytes
 * 0x0a80: count (u8)
 * 0x0a80 + 6 + index * 8: keys / sort values
 */
struct GpState {
    u8 pad_00[0xa60];
    s32 field_a60;          /* 0xa60 */
    u8 pad_a64[8];
    s32 field_a6c;          /* 0xa6c */
    u8 indices[16];         /* 0xa70 */
    u8 count;               /* 0xa80 */
    u8 pad_a81[5];
    struct {
        u8 pad[6];
        u8 key;             /* offset 6 within each 8-byte element */
        u8 pad2;
    } elements[];
};

extern struct GpState D_00000000;

/*
 * func_00164AA0:
 * Initializes indices array with 0, 1, ..., count - 1 (unrolled by 2 for the prefix),
 * then performs a selection sort on the indices based on `elements[index].key`.
 */
void race_voice_queue_init(void) {
    volatile u8 *gp = (volatile u8 *)ps2_gp;
    volatile u8 *indices = gp + 0xa70;
    volatile u8 *pcount = gp + 0xa80;
    s32 i;
    s32 j;
    s32 count;

    *(volatile s32 *)(gp + 0xa60) = -1;
    *(volatile s32 *)(gp + 0xa6c) = 0;

    count = (s32)*pcount;
    i = 0;
    if (count > 0) {
        if (count >= 3) {
            s32 limit = count - 2;
            volatile u8 *p = indices;
            do {
                p[0] = (u8)i;
                p[1] = (u8)(i + 1);
                i += 2;
                p += 2;
            } while (i < limit);
        }

        /* Re-read count from gp+0xa80 (if initial count > 16, indices[16] overwrote gp+0xa80) */
        count = (s32)*pcount;
        while (i < count) {
            indices[i] = (u8)i;
            i++;
        }
    }

    for (i = 0; i < (s32)*pcount - 1; i++) {
        s32 n = (s32)*pcount;
        for (j = i + 1; j < n; j++) {
            u8 idx_i = indices[i];
            u8 idx_j = indices[j];
            /* records are 8 bytes starting AT gp+0xa80 (the count byte), key at +6 */
            if (pcount[idx_j * 8 + 6] < pcount[idx_i * 8 + 6]) {
                indices[j] = idx_i;
                indices[i] = idx_j;
            }
        }
    }
}
