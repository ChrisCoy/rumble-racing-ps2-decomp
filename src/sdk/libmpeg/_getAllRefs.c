/* @orig func_00102278 0x00102278 */
#include "ps2types.h"

/* Forward declarations */
extern void _getRef0(void *obj, s32 arg1, s32 arg2, s32 arg3, s32 size, s32 x, s32 y, s32 ref0, s64 ref1, s64 half, s64 lutSel);
extern void _dualPrimeVector(void *arg0, s32 arg1, s32 arg2, s32 arg3);
extern void _Error1(void *arg0, s32 arg1);

/* Global variables and pointers */
extern s32 D_001DBBF8;
extern s32 D_001DB77C;
extern s32 D_001DB7AC;
extern s32 D_001DB71C;
extern void *D_001DB600;
extern void *D_001DB604;
extern void *D_001DB60C;
extern void *D_001DB610;
extern void *D_001DB618;
extern void *D_001DB61C;
extern u8 D_001E5ED8[];
extern u8 D_001E5EF8[];
extern u8 D_001E5F18[];

/**
 * func_00102278 (_getAllRefs)
 * Collects and dispatches references based on flags and mode settings.
 * Each func_00102928 call gets a (ref0, ref1) pair from pRefs; the last
 * argument is 1 for the second block when the first block was processed.
 */
void _getAllRefs(s32 arg0, s32 arg1, s32 flags, s32 mode, s32 *pRefs, s32 *pIndices, s32 extra) {
    void *refTable[4];
    s32 subBuf[4];
    s32 isMode2;
    s32 stateIndex;
    s32 didFirst = 0;
    void *targetObj;
    s32 val0;
    s32 val1;
    s32 offset;
    u8 *base = (u8 *)&D_001DBBF8;

    /* Reset entry count of the current reference set */
    *(s32 *)(base + *(s32 *)(base + 0x280) * 0x140 + 0x12C) = 0;

    if ((flags & 8) != 0 || D_001DB77C == 2) {
        if (D_001DB7AC == 3) {
            if (mode == 2 || (flags & 8) == 0) {
                _getRef0(D_001DB600, 0, 0, 0, 0x10, arg0, arg1, pRefs[0], pRefs[1], 0, 0);
            } else if (mode == 1) {
                _getRef0(D_001DB600, pIndices[0], 0, 0, 8, arg0, arg1, pRefs[0], pRefs[1] >> 1, mode, 0);
                _getRef0(D_001DB600, pIndices[2], 1, 0, 8, arg0, arg1, pRefs[4], pRefs[5] >> 1, mode, 0);
            } else if (mode == 3) {
                _dualPrimeVector(subBuf, extra, pRefs[0], pRefs[1] >> 1);
                _getRef0(D_001DB600, 0, 0, 0, 8, arg0, arg1, pRefs[0], pRefs[1] >> 1, 1, 0);
                _getRef0(D_001DB600, 1, 0, 0, 8, arg0, arg1, subBuf[0], subBuf[1], 1, 1);
                _getRef0(D_001DB600, 1, 1, 0, 8, arg0, arg1, pRefs[0], pRefs[1] >> 1, 1, 0);
                _getRef0(D_001DB600, 0, 1, 0, 8, arg0, arg1, subBuf[2], subBuf[3], 1, 1);
            } else {
                _Error1(D_001E5ED8, mode);
            }
        } else {
            refTable[0] = D_001DB60C;
            refTable[1] = D_001DB618;
            refTable[2] = D_001DB610;
            refTable[3] = D_001DB61C;

            isMode2 = (D_001DB7AC == 2);
            stateIndex = 0;

            if (D_001DB77C == 2 && D_001DB71C != 0) {
                stateIndex = (isMode2 ^ pIndices[0]) != 0;
            }

            if (mode == 1 || (flags & 8) == 0) {
                val0 = pIndices[0];
                targetObj = refTable[stateIndex * 2 + val0];
                _getRef0(targetObj, 0, 0, 0, 0x10, arg0, arg1, pRefs[0], pRefs[1], 0, 0);
            } else if (mode == 2) {
                val0 = pIndices[0];
                targetObj = refTable[stateIndex * 2 + val0];
                _getRef0(targetObj, 0, 0, 0, 8, arg0, arg1, pRefs[0], pRefs[1], 0, 0);

                stateIndex = 0;
                val1 = pIndices[2];
                if (D_001DB77C == 2 && D_001DB71C != 0) {
                    stateIndex = (isMode2 ^ val1) != 0;
                }
                targetObj = refTable[stateIndex * 2 + val1];
                _getRef0(targetObj, 0, 0, 8, 8, arg0, arg1, pRefs[4], pRefs[5], 0, 0);
            } else if (mode == 3) {
                stateIndex = (D_001DB71C != 0) ? 1 : 0;
                _dualPrimeVector(subBuf, extra, pRefs[0], pRefs[1]);
                targetObj = refTable[isMode2];
                _getRef0(targetObj, 0, 0, 0, 0x10, arg0, arg1, pRefs[0], pRefs[1], 0, 0);

                offset = (stateIndex * 2) + (isMode2 != 0 ? 0 : 1);
                targetObj = refTable[offset];
                _getRef0(targetObj, 0, 0, 0, 0x10, arg0, arg1, subBuf[0], subBuf[1], 0, 1);
            } else {
                _Error1(D_001E5EF8, mode);
            }
        }
        didFirst = 1;
    }

    if ((flags & 4) != 0) {
        if (D_001DB7AC == 3) {
            if (mode == 2) {
                _getRef0(D_001DB604, 0, 0, 0, 0x10, arg0, arg1, pRefs[2], pRefs[3], 0, didFirst);
            } else {
                _getRef0(D_001DB604, pIndices[1], 0, 0, 8, arg0, arg1, pRefs[2], pRefs[3] >> 1, 1, didFirst);
                _getRef0(D_001DB604, pIndices[3], 1, 0, 8, arg0, arg1, pRefs[6], pRefs[7] >> 1, 1, didFirst);
            }
        } else {
            if (mode == 1) {
                targetObj = (pIndices[1] != 0) ? D_001DB61C : D_001DB610;
                _getRef0(targetObj, 0, 0, 0, 0x10, arg0, arg1, pRefs[2], pRefs[3], 0, didFirst);
            } else if (mode == 2) {
                targetObj = (pIndices[1] != 0) ? D_001DB61C : D_001DB610;
                _getRef0(targetObj, 0, 0, 0, 8, arg0, arg1, pRefs[2], pRefs[3], 0, didFirst);
                targetObj = (pIndices[3] != 0) ? D_001DB61C : D_001DB610;
                _getRef0(targetObj, 0, 0, 8, 8, arg0, arg1, pRefs[6], pRefs[7], 0, didFirst);
            } else {
                _Error1(D_001E5F18, mode);
            }
        }
    }
}
