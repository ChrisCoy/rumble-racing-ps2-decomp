/* @orig func_0017E970 0x0017E970 */
#include "ps2types.h"

/*
 * func_0017E970:
 * Initializes a structure from input parameters and configuration,
 * calls func_001532A0 to set up 4 (or 5) sub-elements/channels,
 * and sets flags based on mode/type parameter.
 */

extern void phys_get_box_corner(u32 id, u32 index, void *dest);

void car_build_chassis_desc(u32 id, const u32 *src, u32 mode, u32 *dst) {
    u32 val;

    dst[1] = id;
    dst[32] = 0; /* offset 0x80 */
    dst[27] = src[2]; /* offset 0x6c = src + 8 */

    val = src[4]; /* src + 0x10 */
    if (val == 0) {
        val = src[2]; /* src + 8 */
    }
    dst[28] = val; /* offset 0x70 */

    dst[29] = src[3]; /* offset 0x74 = src + 0xc */

    val = src[5]; /* src + 0x14 */
    if (val == 0) {
        val = src[3]; /* src + 0xc */
    }
    dst[30] = val; /* offset 0x78 */

    phys_get_box_corner(dst[1], 0, &dst[4]);
    phys_get_box_corner(dst[1], 1, &dst[8]);
    phys_get_box_corner(dst[1], 2, &dst[12]);
    phys_get_box_corner(dst[1], 3, &dst[16]);

    dst[25] = src[6];  /* offset 0x64 = src + 0x18 */
    dst[24] = src[12]; /* offset 0x60 = src + 0x30 */

    if (dst[25] != 0) {
        phys_get_box_corner(dst[1], 5, &dst[20]);
        dst[26] = src[7]; /* offset 0x68 = src + 0x1c */
    } else {
        dst[26] = 0;      /* offset 0x68 */
    }

    if (mode == 0x1f || mode == 0x22) {
        dst[0] = 0;
    } else {
        dst[0] = 1;
        if (mode == 9 || mode == 0x1b) {
            dst[0] |= 2;
        }
    }
}
