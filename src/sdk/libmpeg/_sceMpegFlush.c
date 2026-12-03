/* @orig func_00107CB8 0x00107CB8 */
#include "ps2types.h"

/*
 * External references
 */
/* Callee definition takes (arg0, arg1) but the original only reads $a0 (copies it to $a1);
 * pass the same value twice so either form behaves like the original. */
extern void _lastFrame(s32 arg0); /* func_00107D38 */
extern s32 D_001DB704;

/*
 * func_00107CB8 (_sceMpegFlush)
 *
 * Flushes the MPEG decoding state if initialized.
 * Checks flags/pointers in the inner state structure at offset 0x40.
 * If active, calls func_00107D38, calculates elapsed/remaining count,
 * clears the flag, and returns 1. Otherwise returns 0.
 */
s32 _sceMpegFlush(u8 *mp)
{
    u8 *state;
    s32 result;

    state = *(u8 **)(mp + 0x40);
    result = 0;

    if (*(s32 *)(state + 0x04) != 0 && *(s32 *)(state + 0x08) != 0) {
        _lastFrame(D_001DB704);
        result = 1;
        *(s32 *)(mp + 0x08) = D_001DB704 - *(s32 *)(state + 0xAC);
        *(s32 *)(state + 0x04) = 0;
    }

    return result;
}
