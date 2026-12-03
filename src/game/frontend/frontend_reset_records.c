/* @orig func_001891E0 0x001891E0 */
#include "ps2types.h"

/* Callee declarations */
extern void strcpy(void *dst, const void *src);
extern void *ui_string_get(s32 id);

/* Global / data references */
extern u8 D_001EBDA0[];
extern u8 D_001EC0A0[];
extern u8 D_001E8840[];
extern u8 D_00228640[];

/**
 * func_001891E0 - Initializes or resets race records / leaderboard structures.
 *
 * @param mode Operation mode flag (if mode + 1 < 2, i.e., 0 or -1, copies/inits records;
 *             if mode == 1 or -1, resets specific string tables).
 * @param validFlag Secondary condition flag (passed in a1).
 */
void frontend_reset_records(s32 mode, s32 validFlag) {
    s32 i, j, k;

    if ((u32)(mode + 1) < 2) {
        u8 *srcA = D_001EBDA0;
        u8 *baseA = D_00228640;
        u8 *srcB = D_001EC0A0;
        u8 *baseB = D_00228640;

        for (i = 0; i < 8; i++) {
            u8 *curSrcB = srcB;
            u8 *curBaseA = baseA;
            u8 *curSrcA = srcA;
            u8 *curBaseB = baseB;

            for (j = 0; j < 2; j++) {
                u8 *pSrcA = curSrcA;
                u8 *pBaseA = curBaseA;
                u8 *pSrcB = curSrcB;
                u8 *pBaseB = curBaseB;

                for (k = 0; k < 10; k++) {
                    if (validFlag == 0 || k >= 3 || *pSrcA == 0) {
                        *(u8 *)(pBaseA + 0x27C) = 0;
                        *(u32 *)(pBaseA + 0x288) = 0;
                        *(u16 *)(pBaseA + 0x286) = 0;
                    } else {
                        strcpy(pBaseA + 0x27C, pSrcA);
                        *(u32 *)(pBaseA + 0x288) = *(u32 *)(pSrcA + 0xC);
                        *(u16 *)(pBaseA + 0x286) = *(u16 *)(pSrcA + 0xA);
                    }

                    if (validFlag == 0 || k >= 3 || *pSrcB == 0) {
                        *(u8 *)(pBaseB + 0xD7C) = 0;
                        *(u32 *)(pBaseB + 0xD8C) = 0;
                        *(s32 *)(pBaseB + 0xD88) = -1;
                    } else {
                        strcpy(pBaseB + 0xD7C, pSrcB);
                        *(u32 *)(pBaseB + 0xD88) = *(u32 *)(pSrcB + 0xC);
                        *(u32 *)(pBaseB + 0xD8C) = 0;
                    }

                    pSrcA += 0x10;
                    pBaseA += 0x10;
                    pSrcB += 0x14;
                    pBaseB += 0x14;
                }

                if (validFlag == 0 || *curSrcA == 0) {
                    *(u8 *)(curBaseA + 0x31C) = 0;
                    *(u32 *)(curBaseA + 0x328) = 0;
                    *(u16 *)(curBaseA + 0x326) = 0;
                } else {
                    strcpy(curBaseA + 0x31C, curSrcA);
                    *(u32 *)(curBaseA + 0x328) = *(u32 *)(curSrcA + 0xC);
                    *(u16 *)(curBaseA + 0x326) = *(u16 *)(curSrcA + 0xA);
                }

                curSrcA += 0x30;
                curBaseA += 0xB0;
                curSrcB += 0x3C;
                curBaseB += 0xC8;
            }

            srcA += 0x60;
            baseA += 0x160;
            srcB += 0x78;
            baseB += 0x190;
        }
    }

    if (mode == 1 || mode == -1) {
        u8 *ptrA = D_00228640;
        u8 *ptrB = D_00228640;
        s32 outer;

        for (outer = 0; outer < 13; outer++) {
            u8 *pA = ptrA;
            u8 *pB = ptrB;
            s32 inner;

            for (inner = 0; inner < 5; inner++) {
                *(u32 *)(pA + 0x1F24) = 0;
                *(u32 *)(pB + 0x1A10) = 0;
                *(s8 *)(pA + 0x1F20) = -1;
                *(s8 *)(pB + 0x1A0C) = -1;

                if (inner == 0) {
                    void *str1 = ui_string_get(0xA2C);
                    strcpy(pB + 0x1A14, str1);
                    void *str2 = ui_string_get(0xA2C);
                    strcpy(pA + 0x1F28, str2);
                    void *str3 = ui_string_get(0xA2C);
                    strcpy(pA + 0x1F31, str3);
                } else {
                    strcpy(pB + 0x1A14, D_001E8840);
                    strcpy(pA + 0x1F28, D_001E8840);
                    strcpy(pA + 0x1F31, D_001E8840);
                }

                pA += 0x1C;
                pB += 0x14;
            }

            ptrA += 0x8C;
            ptrB += 0x64;
        }
    }
}
