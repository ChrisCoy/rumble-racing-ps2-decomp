/* @orig func_00105990 0x00105990 */
#include "ps2types.h"

/* Callee declarations */
extern u32 _nextBit(s32 nbits);

/* Global declarations */
extern u32 *D_001DB5E4;
extern u32 D_001DB798;
extern u32 D_001DB79C;
extern u32 D_001DB7A0;
extern u32 D_001DB7A4;
extern u32 D_001DB7A8;
extern u32 D_001DB7AC;
extern u32 D_001DB7B0;
extern u32 D_001DB7B4;
extern u32 D_001DB7B8;
extern u32 D_001DB7BC;
extern u32 D_001DB7C0;
extern u32 D_001DB7C4;
extern u32 D_001DB7C8;
extern u32 D_001DB7CC;
extern u32 D_001DB7D0;
extern u32 D_001DB7D4;
extern u32 D_001DB7D8;
extern u32 D_001DB7DC;
extern u32 D_001DB7E0;
extern u32 D_001DBEB4;
extern u32 D_001DBEB8;

#define IPU_CTRL (*(volatile u32 *)0x10002010)

/**
 * _pictureCodingExtension (0x00105990)
 * Parses picture coding extension header bitfields from the MPEG stream via func_001054A8 (getbits)
 * and configures the PS2 IPU_CTRL register accordingly.
 */
void _pictureCodingExtension(void) {
    u32 *pContext;
    u32 val;

    pContext = (u32 *)D_001DB5E4[16]; /* offset 0x40 */

    D_001DB798 = _nextBit(4);
    D_001DB79C = _nextBit(4);
    D_001DB7A0 = _nextBit(4);
    D_001DB7A4 = _nextBit(4);

    val = _nextBit(2);
    D_001DB7A8 = val;
    IPU_CTRL = (IPU_CTRL & ~0x00030000) | (val << 16);

    val = _nextBit(2);
    D_001DB7AC = val;
    if (pContext[53] == 0) { /* offset 0xd4 */
        pContext[53] = val;
    }

    D_001DB7B0 = _nextBit(1);
    D_001DB7B4 = _nextBit(1);
    D_001DB7B8 = _nextBit(1);

    val = _nextBit(1);
    D_001DBEB4 = val;
    IPU_CTRL = (IPU_CTRL & ~0x00400000) | (val << 22);

    val = _nextBit(1);
    D_001DB7BC = val;
    IPU_CTRL = (IPU_CTRL & ~0x00200000) | (val << 21);

    val = _nextBit(1);
    D_001DBEB8 = val;
    IPU_CTRL = (IPU_CTRL & ~0x00100000) | (val << 20);

    D_001DB7C0 = _nextBit(1);
    D_001DB7C4 = _nextBit(1);
    D_001DB7C8 = _nextBit(1);

    val = _nextBit(1);
    D_001DB7CC = val;
    if (val != 0) {
        D_001DB7D0 = _nextBit(1);
        D_001DB7D4 = _nextBit(3);
        D_001DB7D8 = _nextBit(1);
        D_001DB7DC = _nextBit(7);
        D_001DB7E0 = _nextBit(8);
    }
}
