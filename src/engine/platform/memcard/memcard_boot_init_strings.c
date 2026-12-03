/* @orig func_001676C0 0x001676C0 */
#include "ps2types.h"

/*
 * Initializes memory card status/UI string pointer table and track configuration.
 * Note: Metrowerks places the 64-bit store in the jr delay slot.
 */

extern const char D_001E83D0[];
extern const char* D_001EB080;
extern const char* D_001EB084;
extern const char* D_001EB088;
extern const char* D_001EB08C;
extern const char* D_001EB090;
extern const char* D_001EB094;
extern const char* D_001EB098;
extern const char* D_001EB09C;
extern const char* D_001EB0A0;
extern u64 D_001E83E0;

extern const char* D_001F2054;
extern const char* D_001F2058;
extern const char* D_001F205C;
extern const char* D_001F2060;
extern const char* D_001F2064;
extern const char* D_001F2068;
extern const char* D_001F206C;
extern const char* D_001F2070;
extern const char* D_001F2074;
extern const char* D_001F2078;
extern u64 D_001F29B0;

void memcard_boot_init_strings(void) {
    const char* str = D_001E83D0;
    const char* p88 = D_001EB088;
    const char* p80 = D_001EB080;
    const char* p8c = D_001EB08C;
    const char* p90 = D_001EB090;
    const char* p84 = D_001EB084;
    const char* p94 = D_001EB094;
    const char* p98 = D_001EB098;
    const char* p9c = D_001EB09C;
    const char* pa0 = D_001EB0A0;
    u64 val = D_001E83E0;

    D_001F2054 = str;
    D_001F2060 = p88;
    D_001F2058 = p80;
    D_001F2074 = p9c;
    D_001F2078 = pa0;
    D_001F2064 = p8c;
    D_001F2068 = p90;
    D_001F205C = p84;
    D_001F206C = p94;
    D_001F2070 = p98;
    D_001F29B0 = val;
}
