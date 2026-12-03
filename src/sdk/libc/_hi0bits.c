/* @orig func_00119BA0 0x00119BA0 */
#include "ps2types.h"

// Counts the number of leading zero bits in a 32-bit unsigned integer (_hi0bits).
s32 _hi0bits(u32 val) {
    s32 count = 0;

    if (!(val & 0xFFFF0000)) {
        count = 16;
        val <<= 16;
    }
    if (!(val & 0xFF000000)) {
        count += 8;
        val <<= 8;
    }
    if (!(val & 0xF0000000)) {
        count += 4;
        val <<= 4;
    }
    if (!(val & 0xC0000000)) {
        count += 2;
        val <<= 2;
    }
    if ((s32)val < 0) {
        return count;
    }
    count += 1;
    if (!(val & 0x40000000)) {
        return 32;
    }
    return count;
}
