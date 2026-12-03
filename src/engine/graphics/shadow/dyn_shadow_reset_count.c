/* @orig func_001B4670 0x001B4670 */
#include "ps2types.h"

struct Unk001ED0E0 {
    u8 pad_000[0x48c];
    u32 unk_48c;
};

extern struct Unk001ED0E0 *D_001ED0E0;

/* Clears the 32-bit field at offset 0x48c of the object referenced by D_001ED0E0. */
void dyn_shadow_reset_count(void) {
    D_001ED0E0->unk_48c = 0;
}
