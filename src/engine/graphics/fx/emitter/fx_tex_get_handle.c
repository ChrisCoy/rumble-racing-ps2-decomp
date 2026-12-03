#include "ps2types.h"

/* FX texture descriptor table (-0x7b10($gp)), stride 0x40 bytes. */
extern u8 D_FFFF84F0[];

/*
 * fx_tex_get_handle (@orig func_0012EB20)
 *
 * Returns the 32-bit texture handle at offset 0 of FX texture table entry
 * `index`, or 0 when `index == -1`.
 */
u32 fx_tex_get_handle(s32 index)
{
    if (index == -1) {
        return 0;
    }
    return *(u32 *)(D_FFFF84F0 + (index * 0x40));
}
