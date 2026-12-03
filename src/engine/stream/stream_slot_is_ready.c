/* @orig func_00123510 0x00123510 */
#include "ps2types.h"

extern s32 D_001ef9dc;
extern u8 D_001ef9f0[];

/**
 * Returns the ready-flag byte (+0x10) of the active 0xD8-byte stream slot
 * indexed by D_001ef9dc.
 *
 * @orig func_00123510
 */
u8 stream_slot_is_ready(void)
{
    s32 index = D_001ef9dc;
    return D_001ef9f0[index * 0xd8];
}
