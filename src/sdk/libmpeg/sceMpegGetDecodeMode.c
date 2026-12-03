/* @orig func_00107588 0x00107588 */
#include "ps2types.h"

typedef struct {
    u8 pad0[0x94];
    s32 mode0;
    s32 mode1;
    s32 mode2;
} MpegDecodeState;

typedef struct {
    u8 pad0[0x40];
    MpegDecodeState *state;
} MpegHandle;

/* Retrieves the current MPEG decode mode parameters from the handle's internal state. */
void sceMpegGetDecodeMode(MpegHandle *mpeg, s32 *out0, s32 *out1, s32 *out2) {
    MpegDecodeState *state = mpeg->state;
    *out0 = state->mode0;
    *out1 = state->mode1;
    *out2 = state->mode2;
}
