/* @orig func_00106850 0x00106850 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s64 __muldi3(s64 a0, s64 a1);

/*
 * Global declarations
 */
extern void *D_001DB5E4;

/*
 * func_00106850 (_getPtsDtsFlags)
 *
 * Extracts PTS/DTS and packs flags from an input packet structure.
 */
void _getPtsDtsFlags(u8 *pkt, s64 *pPts, s64 *pDts, u64 *pFlags) {
    u8 *ctx = *(u8 **)((u8 *)D_001DB5E4 + 0x40);

    if (*(s32 *)(ctx + 0x70) == 0) {
        *pPts = *(s64 *)(pkt + 0x18);
    } else {
        s64 pts = *(s64 *)(pkt + 0x18);
        if (pts >= 0) {
            *pPts = pts;
        } else {
            s32 offset = *(s32 *)(ctx + 0x80);
            if (offset < 0) {
                *pPts = pts;
            } else {
                s32 s0 = (s32)*(s64 *)(ctx + 0x88);
                s64 a1_78 = *(s64 *)(ctx + 0x78);
                s32 s2 = s0 & 1;
                s64 v0_res = __muldi3(s2, a1_78 & 1);
                s32 s6 = *(s32 *)(ctx + 0x90);
                s32 s1 = (s32)__muldi3(v0_res, s6 & 1);
                s64 res3 = __muldi3(*(s64 *)(ctx + 0x78), s0);
                s32 term = (s32)((res3 << 31) >> 32);

                *pPts = (s64)(offset + term + s1);

                if (__muldi3(s2, *(s64 *)(ctx + 0x78) & 1) != 0) {
                    *(s32 *)(ctx + 0x90) = s6 + 1;
                }
            }
        }
    }

    if (*(s32 *)(ctx + 0xf8) == 2) {
        s64 overridePts = *(s64 *)(ctx + 0xf0);
        if (overridePts >= 0) {
            *pPts = overridePts;
            *(s32 *)(ctx + 0xf8) = 0;
            *(s64 *)(ctx + 0xf0) = -1LL;
        }
    }

    *pDts = *(s64 *)(pkt + 0x20);

    *pFlags = ((u64)(s64)*(s32 *)(pkt + 0x40) << 5)
            | ((u64)(s64)*(s32 *)(pkt + 0x3c) << 6)
            | ((u64)(s64)*(s32 *)(pkt + 0x34) << 8)
            | ((u64)(s64)*(s32 *)(pkt + 0x2c))
            | ((u64)(s64)*(s32 *)(pkt + 0x30) << 3)
            | ((u64)(s64)*(s32 *)(pkt + 0x38) << 7);
}
