/* @orig func_00104188 0x00104188 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 _doMC(s32);
extern s32 _waitBdecOut(void);
extern s32 _slice0(s32, s32);
extern void _waitIpuIdle(void);
extern void _Error(void *);

/*
 * External data / hardware registers
 * 0x001e0000 - 0x48d8 = 0x001db728
 * 0x001e0000 - 0x48d4 = 0x001db72c
 * 0x001e0000 - 0x4854 = 0x001db7ac
 * 0x001e0000 - 0x4408 + 0x280 = 0x001dbe78
 * 0x001e0000 - 0x4408 + 0x284 = 0x001dbe7c
 * 0x001e5fa8 = D_001E5FA8
 */
extern s32 D_001DB728;
extern s32 D_001DB72C;
extern s32 D_001DB7AC;
extern s32 D_001DBE78;
extern s32 D_001DBE7C;
extern u8 D_001E5FA8[];

#define REG_D9_CHCR (*(volatile u32 *)0x1000D400)

/*
 * func_00104188 (_pictureData0)
 *
 * Prepares image dimensions and repeatedly calls func_001043D8 until complete,
 * coordinates DMAC SPR transfer, and performs status checks and error cleanup.
 */
s32 _pictureData0(s32 arg0) {
    s32 size;
    s32 status;
    s32 ret;

    D_001DBE7C = 0;
    D_001DBE78 = 0;

    /* 0x00e68818: mult $a3, $a2 -> mflo $s1 */
    size = D_001DB728 * D_001DB72C;
    if (D_001DB7AC != 3) {
        size >>= 1;
    }

    do {
        do {
            status = _slice0(arg0, size);
        } while (status == 1);
    } while (status == 3);

    _waitIpuIdle();

    if (_waitBdecOut() == 0) {
        status = 2;
    }

    ret = (status < 1);

    /* Poll DMAC channel 9 (fromSPR) CHCR STR bit until transfer finishes */
    while ((REG_D9_CHCR >> 8) & 1) {
    }

    if (status == 0) {
        _doMC(D_001DBE78 < 1);
    }

    if ((u32)(status - 1) < 2) {
        _Error(D_001E5FA8);
    }

    return ret;
}
