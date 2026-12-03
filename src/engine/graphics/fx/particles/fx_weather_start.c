/* @orig func_001CB160 0x001CB160 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 heap_alloc(s32 arg0, s32 arg1, s32 arg2);
extern void fx_weather_setup(u32 arg0);

/*
 * Global pointer reference
 * -0x3cfc($gp) corresponds to 0x001ed9f4
 */
extern u8 *D_001ED9F4;

/*
 * func_001CB160
 *
 * Checks a flag at offset 0x14 (or byte 5 of word pointer). If non-zero,
 * allocates/initializes a buffer via func_00120E60(0x7d00, 2, 0x10),
 * stores the returned pointer into *D_001ED9F4, and calls func_001CAFB0.
 */
void fx_weather_start(u32 arg0)
{
    if (D_001ED9F4[0x14] != 0) {
        *(u32 *)D_001ED9F4 = heap_alloc(0x7d00, 2, 0x10);
        fx_weather_setup(arg0);
    }
}
