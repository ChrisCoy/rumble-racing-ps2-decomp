/* @orig func_00106818 0x00106818 */
#include "ps2types.h"

struct OutputState {
    u8 pad00[8];
    s32 mode;
    u8 pad0C[0xA0];
    u32 value;
};

struct OutputHolder {
    u8 pad00[0x40];
    struct OutputState *state;
};

extern struct OutputHolder *D_001DB5E4;
extern u32 D_001DB704;
extern s32 D_001DBE80;

/* Marks the current output state as mode 2 (recording D_001DB704 if not already set), then sets D_001DBE80. */
void _markOutput(void) {
    struct OutputState *state = D_001DB5E4->state;

    if (state->mode != 2) {
        state->mode = 2;
        state->value = D_001DB704;
    }
    D_001DBE80 = 1;   /* sw in the jr delay slot (0x10684C) */
}
