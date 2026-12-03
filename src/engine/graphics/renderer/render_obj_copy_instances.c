/* @orig func_0016A380 0x0016A380 */
#include "ps2types.h"

/*
 * Copies and initializes per-instance elements from param_1 into param_3.
 * If param_2 == -1, processes all elements [0, count - 1], where count = **(s32**)(param_1 + 0xc).
 * Otherwise processes element index param_2 only.
 * 128-bit transfers (e.g. at offset 0x30, 0x40, 0x50) correspond to 16-byte blocks / vectors.
 */

typedef struct Vec128 {
    u32 w[4];
} Vec128;

void render_obj_copy_instances(u8 *src, s32 index, u8 *dst)
{
    s32 start;
    s32 end;
    s32 i;
    s32 j;

    if (index == -1) {
        start = 0;
        end = **(s32 **)(src + 0xc) - 1;
    } else {
        start = index;
        end = index;
    }

    for (i = start; i <= end; i++) {
        u8 *elem = *(u8 **)(src + 0xc) + (i << 5);

        *(Vec128 *)(dst + 0x30) = *(Vec128 *)(elem + 0x10);
        *(Vec128 *)(dst + 0x40) = *(Vec128 *)(elem + 0x20);

        for (j = 0; j < 4; j++) {
            u8 *s = src + (j << 2);
            u8 *s10 = *(u8 **)(s + 0x10);
            u8 *s20 = *(u8 **)(s + 0x20);
            u32 val20 = 0;

            *(u32 *)(dst + 0x10 + (j << 2)) = *(u32 *)(*(u8 **)(s10 + 0x18) + (i << 2));

            if (s20 != NULL) {
                val20 = *(u32 *)(*(u8 **)(s20 + 0x18) + (i << 2));
            }
            *(u32 *)(dst + 0x20 + (j << 2)) = val20;
        }

        *(u32 *)(dst + 0x64) = *(u32 *)(src + 0x64);

        {
            u8 *p10 = *(u8 **)(dst + 0x10);
            u8 *sub = *(u8 **)(p10 + 0x10);
            *(Vec128 *)(dst + 0x50) = *(Vec128 *)(sub + 0x48);
            *(f32 *)(dst + 0x60) = *(f32 *)(sub + 0x58);
        }

        *(u32 *)(dst + 0x68) = 0;
        *(u32 *)(dst + 0x0c) = 0;

        dst += 0x80;
    }
}
