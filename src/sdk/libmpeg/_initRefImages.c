/* @orig func_00108510 0x00108510 */
#include "ps2types.h"

extern s32 D_001DB70C;
extern s32 D_001DB710;

/*
 * func_00108510 (_initRefImages)
 *
 * Initializes reference image address pointers with physical address mask
 * (0x0FFFFFFF) and uncached memory space bit (0x20000000).
 * Calculates an offset based on dimensions from D_001DB70C and D_001DB710.
 */
void _initRefImages(u32 *dst0, u32 *dst1, u32 *dst2, u32 *dst3,
                   u32 *dst4, u32 *dst5, u32 *dst6, u32 *dst7,
                   u32 *dst8, u32 base0, u32 base1, u32 base2)
{
    s32 total = D_001DB70C * D_001DB710;
    s32 blocks;
    u32 offset;
    u32 val0;
    u32 val1;
    u32 val2;

    if (total < 0) {
        blocks = (total + 0x1FF) >> 9;
    } else {
        blocks = total >> 9;
    }

    offset = (u32)(blocks * 0x180);

    val0 = (base0 & 0x0FFFFFFF) | 0x20000000;
    val1 = (base1 & 0x0FFFFFFF) | 0x20000000;
    val2 = (base2 & 0x0FFFFFFF) | 0x20000000;

    *dst0 = val0;
    *dst1 = val1;
    *dst2 = val2;

    *dst3 = val0;
    *dst4 = val1;
    *dst5 = val2;

    *dst6 = ((base0 + offset) & 0x0FFFFFFF) | 0x20000000;
    *dst7 = ((base1 + offset) & 0x0FFFFFFF) | 0x20000000;
    *dst8 = ((base2 + offset) & 0x0FFFFFFF) | 0x20000000;
}
