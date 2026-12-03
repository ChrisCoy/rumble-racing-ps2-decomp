/* @orig func_0010B950 0x0010B950 */
#include "ps2types.h"

struct D_001F7518_t {
    u8 pad_00[0x14];
    u32 field_14;
    u32 field_18;
};

extern struct D_001F7518_t D_001F7518;

/* Updates two state fields at 0x001F752C and 0x001F7530, returning the previous value of 0x001F752C. */
u32 sceSifSetCmdBuffer(u32 val1, u32 val2) {
    u32 prev = D_001F7518.field_14;
    D_001F7518.field_18 = val2;
    D_001F7518.field_14 = val1;
    return prev;
}
