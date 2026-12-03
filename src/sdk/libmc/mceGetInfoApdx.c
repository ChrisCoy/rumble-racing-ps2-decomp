/* @orig func_00112E98 0x00112E98 */
#include "ps2types.h"

/*
 * Global pointers at 0x001FBAA8, 0x001FBAAC, 0x001FBAB0:
 * lui $v0, 0x20 => 0x00200000 - 0x4558 = 0x001FBAA8
 * lui $v0, 0x20 => 0x00200000 - 0x4554 = 0x001FBAAC
 * lui $v0, 0x20 => 0x00200000 - 0x4550 = 0x001FBAB0
 */
extern u32 *D_001FBAA8;
extern u32 *D_001FBAAC;
extern u32 *D_001FBAB0;

/*
 * mceGetInfoApdx (func_00112E98)
 *
 * Sets bit 29 (0x20000000 uncached / kseg1 mapping or flag) on the input pointer,
 * then copies 3 words to external buffer pointers if those pointers are non-NULL:
 * - *(u32 *)D_001FBAA8 = ptr[0] (offset 0x00)
 * - *(u32 *)D_001FBAAC = ptr[1] (offset 0x04)
 * - *(u32 *)D_001FBAB0 = ptr[36] (offset 0x90)
 */
void mceGetInfoApdx(u8 *ptr) {
    ptr = (u8 *)((u32)ptr | 0x20000000);

    if (D_001FBAA8 != NULL) {
        *D_001FBAA8 = *(u32 *)(ptr + 0x00);
    }

    if (D_001FBAAC != NULL) {
        *D_001FBAAC = *(u32 *)(ptr + 0x04);
    }

    if (D_001FBAB0 != NULL) {
        *D_001FBAB0 = *(u32 *)(ptr + 0x90);
    }
}
