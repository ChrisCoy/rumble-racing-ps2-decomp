#include "ps2types.h"

extern volatile u8 D_001ef9c4; /* speech stream state flags */
extern u32 D_001ef648;         /* speech timeout / deadline */

/*
 * Marks the active speech stream finished: clears playing bit (0x10), sets
 * done bit (0x08) if both playing/starting bits (0x30) are clear, and zeroes D_001ef648.
 */
void stream_speech_on_finish(void)
{
    u8 flags;

    D_001ef9c4 &= 0xef;
    flags = D_001ef9c4;
    if ((flags & 0x30) == 0) {
        D_001ef9c4 = flags | 0x08;
    }
    D_001ef648 = 0;
}
