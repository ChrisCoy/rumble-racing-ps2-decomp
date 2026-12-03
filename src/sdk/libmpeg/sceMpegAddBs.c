/* @orig func_00107458 0x00107458 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern s32 D_001DB5E8;
extern s32 D_001DB700;

extern void _sendDataToIPU(s32 addr, s32 size);

/*
 * sceMpegAddBs: aligns (size + 19) toward zero to a 16-byte boundary,
 * stores the bitstream address and aligned size in globals,
 * and tail-calls func_00107F78.
 */
void sceMpegAddBs(void *mp, s32 addr, s32 size) {
    s32 aligned = ((size + 19) / 16) * 16;

    D_001DB5E8 = addr;
    D_001DB700 = aligned;

    _sendDataToIPU(addr, aligned);
}
