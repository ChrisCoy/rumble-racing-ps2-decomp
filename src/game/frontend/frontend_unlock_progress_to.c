/* @orig func_001870C0 0x001870C0 */
#include "ps2types.h"

/*
 * func_001870C0
 * Updates grid/track occupancy and flag tables for a given index/checkpoint count.
 */

struct TrackEntry {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s32 unkC;
    s32 unk10;
    s32 unk14;
    s32 flag;
    s32 count;
};

extern u8 D_00228640[];
extern struct TrackEntry D_001EBA00[];
extern s16 D_001EBBE0[];

void frontend_unlock_progress_to(s32 limit)
{
    s32 maxVal = 0;
    s32 i;

    if (limit >= 0) {
        for (i = 0; i <= limit; i++) {
            if (i < 13) {
                *(u8 *)(D_00228640 + i * 14 + 0x17E) = 1;
            }
            if (i >= 12) {
                *(u8 *)(D_00228640 + 0xE3) = 1; // 0x00228723
            }

            *(u8 *)(D_00228640 + 0x16D + D_001EBA00[i + 1].unk4 + D_001EBA00[i + 1].unk0 * 2) = 1;

            if (i != 0) {
                s32 j;
                for (j = 0; j < 3; j++) {
                    s16 val = D_001EBBE0[(i - 1) * 3 + j];
                    if (val != -1) {
                        u8 *ptr = D_00228640 + 0x102 + val * 3;
                        if (*ptr == 0) {
                            *ptr = 1;
                        }
                    }
                }

                if (D_001EBA00[i].flag != 0) {
                    maxVal = D_001EBA00[i].count + 1;
                }
            }
        }
    }

    if (maxVal < 0) {
        maxVal = 0;
    } else if (maxVal > 2) {
        maxVal = 2;
    }

    if (maxVal != 0) {
        s32 outer = maxVal;
        u8 *dstBase = D_00228640 + maxVal;
        do {
            u8 *src = D_00228640;
            u8 *dst = dstBase;
            s32 k;

            for (k = 0; k < 36; k++) {
                if (src[0x102] == 1) {
                    dst[0x102] = 1;
                }
                src += 3;
                dst += 3;
            }
            dstBase--;
            outer--;
        } while (outer != 0);
    }
}
