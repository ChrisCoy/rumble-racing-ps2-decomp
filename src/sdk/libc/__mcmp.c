/* @orig func_0011A1C8 0x0011A1C8 */
#include "ps2types.h"

// Multi-precision integer comparison (__mcmp).
// Compares lengths at offset 0x10; if different, returns length difference.
// Otherwise, compares words in reverse order from the end of the arrays (starting at offset 0x14).
// Returns 1 if a > b, -1 if a < b, and 0 if equal.
s32 __mcmp(const void *a, const void *b) {
    s32 len_b = *(const s32 *)((const u8 *)b + 0x10);
    s32 diff = *(const s32 *)((const u8 *)a + 0x10) - len_b;

    if (diff != 0) {
        return diff;
    }

    const u32 *base_a = (const u32 *)((const u8 *)a + 0x14);
    const u32 *ptr_a = (const u32 *)((const u8 *)base_a + (len_b << 2));
    const u32 *ptr_b = (const u32 *)((const u8 *)b + 0x14 + (len_b << 2));

    do {
        ptr_a--;
        ptr_b--;
        u32 val_a = *ptr_a;
        u32 val_b = *ptr_b;
        if (val_a != val_b) {
            return (val_a < val_b) ? -1 : 1;
        }
    } while (base_a < ptr_a);

    return 0;
}
