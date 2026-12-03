/* @orig func_00105CD8 0x00105CD8 */
#include "ps2types.h"

/* Forward declarations of external functions */
extern s32 _nextBit(s32 bits);
extern void _extensionAndUserData(void);

/* External data definitions based on addresses referenced */
extern s32 D_001DB538;
extern s32 D_001DB53C;
extern s32 D_001DB540;
extern u32 *D_001DB5E4;
extern s32 D_001DB81C;
extern s32 D_001DB820;
extern s32 D_001DB824;
extern s32 D_001DB828;
extern s32 D_001DB82C;
extern s32 D_001DB830;
extern s32 D_001DB834;

/**
 * Parses MPEG video Group of Pictures (GOP) header bitfields and updates stream state.
 */
void _groupOfPicturesHeader(void) {
    u32 *context;

    D_001DB538 = D_001DB53C + 1;
    context = (u32 *)*(u32 *)((u8 *)D_001DB5E4 + 0x40);
    *(u32 *)((u8 *)context + 0xE8) = 0;
    D_001DB540 = 1;

    D_001DB81C = _nextBit(1);
    D_001DB820 = _nextBit(5);
    D_001DB824 = _nextBit(6);
    _nextBit(1);
    D_001DB828 = _nextBit(6);
    D_001DB82C = _nextBit(6);
    D_001DB830 = _nextBit(1);
    D_001DB834 = _nextBit(1);

    _extensionAndUserData();
}
