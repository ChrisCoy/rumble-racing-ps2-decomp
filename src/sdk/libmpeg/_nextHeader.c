/* @orig func_001056E8 0x001056E8 */
#include "ps2types.h"

/*
 * Reads headers in a loop. Handles specific chunk / tag identifiers:
 * - 0x1b3: calls func_00108070 and continues
 * - 0x1b8: calls func_00105CD8 and continues
 * - 0x1b7: loop ends and returns 0
 * - 0x100: processes header via func_00105810 / func_00107698 and returns D_001DB77C
 * - others: continue looping
 */

extern s32 _nextBit(s32);
extern void _nextStartCode(void);
extern void _pictureHeader(void);
extern void _groupOfPicturesHeader(void);
extern void _dispatchMpegCallback(s32, void *);
extern void _sequenceHeader(void);

extern s32 D_001DB5E4;
extern u64 D_001DBE88;
extern u64 D_001DBE90;
extern s32 D_001DB77C;

s32 _nextHeader(void) {
    struct {
        s32 tag;
        s32 pad;
        u64 val1;
        u64 val2;
    } sp;

    while (1) {
        s32 chunkId;

        _nextStartCode();
        chunkId = _nextBit(0x20);

        switch (chunkId) {
            case 0x1b3:
                _sequenceHeader();
                break;

            case 0x100:
                _pictureHeader();
                sp.tag = 5;
                sp.val1 = (u64)-1;
                sp.val2 = (u64)-1;
                _dispatchMpegCallback(D_001DB5E4, &sp);
                D_001DBE88 = sp.val1;
                D_001DBE90 = sp.val2;
                return D_001DB77C;

            case 0x1b7:
                return 0;

            case 0x1b8:
                _groupOfPicturesHeader();
                break;

            default:
                break;
        }
    }
}
