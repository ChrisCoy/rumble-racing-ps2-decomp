/* @orig func_0011B4C8 0x0011B4C8 */
#include "ps2types.h"

extern s32 *localeconv(void); /* func_00118850 */
extern s32 __swsetup(s32); /* func_0011CCD0 */
extern s32 __sbprintf(s32, const char *, va_list); /* func_0011B398 */
extern s32 _mbtowc_r(void *reent, volatile u32 *pwc, const u8 *s, u32 n); /* original also passes &state in $t0, unused by the callee */
extern s32 __sprint(s32, void *); /* func_0011B350 */
extern s8 __umoddi3(u64, s32); /* func_0011E3D0 */
extern u64 __udivdi3(u64, s32); /* func_0011DE00 */
extern s32 strlen(const void *); /* func_0011B058 */
extern s32 libm_isinfd(u64); /* func_001158C0 */
extern s32 libm_isnand(u64); /* func_00115908 */
extern char *vfprintf_cvt(u32, u64, s32, u32, char *, s32 *, s32, s32 *); /* func_0011C9E0 */
extern s32 exponent(void *, s32, s32); /* func_0011CB90 */
extern s32 dpcmp(u64, s32); /* func_0011F308 */
extern s32 memchr(const char *, s32, s32); /* func_0011946C */

extern void *_impure_ptr; /* D_001DC34C */
extern u32 D_001DC350;
extern char D_001E736F[];
extern char D_001E7370[];
extern char D_001E7398[];
extern char D_001E73A0[];
extern char D_001E73B8[];
extern char D_001E73C0[];
extern char D_001E73D8[];
extern char D_001E73F8[];
extern char D_001E7400[];

s32 _vfprintf_r(u32 param_1, s32 param_2, const char *param_3, va_list param_4) {
    u16 uVar1;
    char cVar3;
    s32 *piVar4;
    s32 iVar5;
    s32 pcVar6;
    s32 pcVar7;
    s32 lVar8;
    s32 lVar9;
    u64 uVar12;
    char *pcVar15;
    u32 uVar19;
    u32 uVar20;
    u32 uVar21;
    char auStack_2d0[16];
    struct {
        s32 *iov;
        s32 iovcnt;
        s32 resid;
    } uio;
    s32 aiStack_2b0[16];
    char acStack_270[352];
    char cStack_110[2];
    char cStack_100;
    char acStack_ff[3];
    s32 iStack_fc;
    u32 uStack_f8;
    s32 pcStack_f4;
    s32 iStack_f0;
    u32 uStack_ec;
    s32 iStack_e8;
    const char *pcStack_e4;
    s32 iStack_e0;
    s32 pcStack_dc;
    s32 iStack_d8;
    u64 uStack_d0;
    s32 iStack_c8;
    s32 pcStack_c4;
    s32 pcStack_c0;
    const char *pcStack_bc;
    u8 *ap = (u8 *)param_4;

#define VA8_S32()   (ap += 8, *(s32 *)(ap - 8))
#define VA8_U32()   (ap += 8, *(u32 *)(ap - 8))
#define VA8_S16()   (ap += 8, *(s16 *)(ap - 8))
#define VA8_U16()   (ap += 8, *(u16 *)(ap - 8))
#define VA8_U8()    (ap += 8, *(u8  *)(ap - 8))
#define VA8_S64()   (ap += 8, *(s64 *)(ap - 8))
#define VA8_U64()   (ap += 8, *(u64 *)(ap - 8))
#define VA8_PTR(T)  (ap += 8, *(T   *)(ap - 8))

    uStack_ec = param_1;
    iStack_e8 = param_2;
    piVar4 = localeconv();
    iStack_d8 = *piVar4;
    uVar1 = *(u16 *)(iStack_e8 + 0xC);
    uStack_f8 = 0;
    if ((uVar1 & 8) == 0 || *(s32 *)(iStack_e8 + 0x10) == 0) {
        if (__swsetup(iStack_e8) != 0) {
            return -1;
        }
        uVar1 = *(u16 *)(iStack_e8 + 0xC);
    }
    uio.iov = aiStack_2b0;
    if ((uVar1 & 0x1A) == 10 && *(s16 *)(iStack_e8 + 0xE) >= 0) {
        return __sbprintf(iStack_e8, param_3, param_4);
    }
    uio.resid = 0;
    uio.iovcnt = 0;
    pcStack_e4 = param_3;
    iStack_e0 = 0;
    const char *startPtr = pcStack_e4;
    piVar4 = uio.iov;

    for (;;) {
        lVar8 = _mbtowc_r((void *)_impure_ptr, (volatile u32 *)&iStack_fc, (const u8 *)pcStack_e4, D_001DC350);
        if (lVar8 > 0) {
            pcStack_e4 += lVar8;
            if (iStack_fc != 0x25) {
                continue;
            }
            pcStack_e4 -= 1;
        }
        iVar5 = (s32)(pcStack_e4 - startPtr);
        if (iVar5 != 0) {
            piVar4[0] = (s32)startPtr;
            piVar4[1] = iVar5;
            piVar4 += 2;
            uio.resid += iVar5;
            uio.iovcnt += 1;
            if (uio.iovcnt > 7) {
                if (__sprint(iStack_e8, &uio) != 0) {
                    goto LAB_0011c99c;
                }
                piVar4 = aiStack_2b0;
            }
            iStack_e0 += iVar5;
        }
        if (lVar8 <= 0) {
            break;
        }
        uVar20 = 0;
        pcStack_c4 = 0;
        pcStack_e4 += 1;
        pcStack_dc = 0;
        acStack_ff[0] = '\0';
        cVar3 = *pcStack_e4;
        pcVar7 = -1;

LAB_0011b68c:
        lVar8 = (s32)cVar3;
        pcStack_e4 += 1;
LAB_0011b6a0:
        uVar21 = uVar20;
        switch (lVar8) {
        case 0x20:
            if (acStack_ff[0] == '\0') {
                acStack_ff[0] = ' ';
            }
            cVar3 = *pcStack_e4;
            goto LAB_0011b68c;
        case 0x23:
            uVar20 |= 1;
            cVar3 = *pcStack_e4;
            goto LAB_0011b68c;
        case 0x2A:
            pcStack_dc = VA8_S32();
            if (pcStack_dc < 0) {
                pcStack_dc = -pcStack_dc;
                uVar20 |= 4;
            }
            cVar3 = *pcStack_e4;
            goto LAB_0011b68c;
        case 0x2B:
            acStack_ff[0] = '+';
            cVar3 = *pcStack_e4;
            goto LAB_0011b68c;
        case 0x2D:
            uVar20 |= 4;
            cVar3 = *pcStack_e4;
            goto LAB_0011b68c;
        case 0x2E:
            cVar3 = *pcStack_e4;
            lVar8 = (s32)cVar3;
            pcStack_e4 += 1;
            if (lVar8 == 0x2A) {
                s32 prec = VA8_S32();
                cVar3 = *pcStack_e4;
                pcVar7 = (prec > -2) ? prec : -1;
                goto LAB_0011b68c;
            }
            iVar5 = 0;
            while ((u32)(cVar3 - '0') < 10U) {
                iVar5 = iVar5 * 10 + (cVar3 - '0');
                cVar3 = *pcStack_e4;
                lVar8 = (s32)cVar3;
                pcStack_e4 += 1;
            }
            pcVar7 = (iVar5 > -2) ? iVar5 : -1;
            goto LAB_0011b6a0;
        case 0x30:
            uVar20 |= 0x80;
            cVar3 = *pcStack_e4;
            goto LAB_0011b68c;
        case 0x31: case 0x32: case 0x33: case 0x34: case 0x35:
        case 0x36: case 0x37: case 0x38: case 0x39:
            pcStack_dc = 0;
            do {
                pcStack_dc = pcStack_dc * 10 + (lVar8 - '0');
                cVar3 = *pcStack_e4;
                lVar8 = (s32)cVar3;
                pcStack_e4 += 1;
            } while ((u32)(cVar3 - '0') < 10U);
            goto LAB_0011b6a0;
        case 0x44:
            uVar20 |= 0x10;
            /* fallthrough */
        case 100:
        case 0x69:
            if (uVar20 & 0x10) {
                uVar12 = (u64)VA8_S64();
            } else if (uVar20 & 0x40) {
                uVar12 = (u64)(s64)VA8_S16();
            } else {
                uVar12 = (u64)(s64)VA8_S32();
            }
            iVar5 = 1;
            if ((s64)uVar12 < 0) {
                uVar12 = (u64)-(s64)uVar12;
                acStack_ff[0] = '-';
            }
            goto LAB_0011bc1c;
        case 0x45:
        case 0x47:
        case 0x65:
        case 0x66:
        case 0x67:
            if (pcVar7 == -1) {
                pcVar7 = 6;
            } else if ((lVar8 == 0x67 || lVar8 == 0x47) && pcVar7 == 0) {
                pcVar7 = 1;
            }
            uStack_d0 = VA8_U64();
            if (libm_isinfd(uStack_d0) == 0) {
                if (libm_isnand(uStack_d0) == 0) {
                    uVar21 = uVar20 | 0x100;
                    pcVar15 = vfprintf_cvt(uStack_ec, uStack_d0, pcVar7, uVar21, &cStack_100, &pcStack_f4, lVar8, &iStack_f0);
                    if (lVar8 == 0x67 || lVar8 == 0x47) {
                        if (pcStack_f4 < -3 || pcVar7 < pcStack_f4) {
                            lVar8 = (lVar8 != 0x67) ? 0x45 : 0x65;
                        } else {
                            lVar8 = 0x67;
                        }
                    }
                    if (lVar8 < 0x66) {
                        pcStack_f4 -= 1;
                        iStack_c8 = exponent(auStack_2d0, pcStack_f4, lVar8);
                        pcVar6 = iStack_c8 + iStack_f0;
                        if (iStack_f0 > 1 || (uVar20 & 1) != 0) {
                            pcVar6 += 1;
                        }
                    } else if (lVar8 == 0x66) {
                        pcVar6 = pcVar7 + 2;
                        if (pcStack_f4 > 0) {
                            if (pcVar7 != 0 || (uVar20 & 1) != 0) {
                                pcVar6 = pcStack_f4 + 1 + pcVar7;
                            } else {
                                pcVar6 = pcStack_f4;
                            }
                        }
                    } else if (pcStack_f4 < iStack_f0) {
                        pcVar6 = (pcStack_f4 < 1) ? ((iStack_f0 + 2) - pcStack_f4) : (iStack_f0 + 1);
                    } else {
                        pcVar6 = pcStack_f4 + (uVar20 & 1);
                    }
                    if (cStack_100 != '\0') {
                        acStack_ff[0] = '-';
                    }
                } else {
                    pcVar6 = 3;
                    pcVar15 = D_001E7398;
                }
            } else {
                if (dpcmp(uStack_d0, 0) < 0) {
                    acStack_ff[0] = '-';
                }
                pcVar6 = 3;
                pcVar15 = D_001E736F + 0x21;
            }
            uVar19 = uVar21 & 0x84;
            uVar20 = uVar21;
            goto LAB_0011bda0;
        case 0x4C:
            uVar20 |= 8;
            cVar3 = *pcStack_e4;
            goto LAB_0011b68c;
        case 0x4F:
            uVar20 |= 0x10;
            /* fallthrough */
        case 0x6F:
            uVar12 = (uVar20 & 0x10) ? VA8_U64() : ((uVar20 & 0x40) ? (u64)VA8_U16() : (u64)VA8_U32());
            iVar5 = 0;
            acStack_ff[0] = '\0';
            goto LAB_0011bc1c;
        case 0x55:
            uVar20 |= 0x10;
            /* fallthrough */
        case 0x75:
            uVar12 = (uVar20 & 0x10) ? VA8_U64() : ((uVar20 & 0x40) ? (u64)VA8_U16() : (u64)VA8_U32());
            iVar5 = 1;
            acStack_ff[0] = '\0';
            goto LAB_0011bc1c;
        case 0x58:
            pcStack_bc = D_001E73C0;
            goto LAB_0011bbd4;
        case 99:
            pcVar15 = acStack_270;
            pcVar6 = 1;
            acStack_ff[0] = '\0';
            acStack_270[0] = (char)VA8_U8();
            uVar19 = uVar21 & 0x84;
            uVar20 = uVar21;
            goto LAB_0011bda0;
        case 0x68:
            uVar20 |= 0x40;
            cVar3 = *pcStack_e4;
            goto LAB_0011b68c;
        case 0x6C:
            cVar3 = *pcStack_e4;
            if (cVar3 == 'l') {
                pcStack_e4 += 1;
                uVar20 |= 0x20;
                cVar3 = *pcStack_e4;
            } else {
                uVar20 |= 0x10;
            }
            goto LAB_0011b68c;
        case 0x6E:
            startPtr = pcStack_e4;
            if ((uVar20 & 0x10) == 0) {
                if ((uVar20 & 0x40) == 0) {
                    *VA8_PTR(s32 *) = iStack_e0;
                } else {
                    *VA8_PTR(s16 *) = (s16)iStack_e0;
                }
            } else {
                *VA8_PTR(s64 *) = (s64)iStack_e0;
            }
            continue;
        case 0x70:
            iVar5 = 2;
            pcStack_bc = D_001E73A0;
            uVar20 |= 2;
            lVar8 = 0x78;
            uVar12 = (u64)(s64)VA8_S32();
            acStack_ff[0] = '\0';
            goto LAB_0011bc1c;
        case 0x71:
            uVar20 |= 0x20;
            cVar3 = *pcStack_e4;
            goto LAB_0011b68c;
        case 0x73:
            pcVar15 = VA8_PTR(char *);
            if (pcVar15 == (char *)0) {
                pcVar15 = D_001E73B8;
            }
            if (pcVar7 < 0) {
                pcVar6 = strlen(pcVar15);
            } else {
                lVar9 = memchr(pcVar15, 0, pcVar7);
                pcVar6 = pcVar7;
                if (lVar9 != 0 && (lVar9 - (s32)pcVar15) < pcVar7) {
                    pcVar6 = lVar9 - (s32)pcVar15;
                }
            }
            acStack_ff[0] = '\0';
            uVar19 = uVar21 & 0x84;
            uVar20 = uVar21;
            goto LAB_0011bda0;
        case 0x78:
            pcStack_bc = D_001E73A0;
LAB_0011bbd4:
            uVar12 = (uVar20 & 0x10) ? VA8_U64() : ((uVar20 & 0x40) ? (u64)VA8_U16() : (u64)VA8_U32());
            iVar5 = 2;
            if ((uVar20 & 1) != 0 && uVar12 != 0) {
                uVar20 |= 2;
            }
            acStack_ff[0] = '\0';
            goto LAB_0011bc1c;
        default:
            pcVar15 = acStack_270;
            if (lVar8 == 0) {
                goto LAB_0011c978;
            }
            acStack_270[0] = (char)lVar8;
            pcVar6 = 1;
            acStack_ff[0] = '\0';
            uVar19 = uVar21 & 0x84;
            uVar20 = uVar21;
            goto LAB_0011bda0;
        }

LAB_0011bc1c:
        pcStack_c4 = pcVar7;
        if (pcVar7 >= 0) {
            uVar20 &= ~0x80U;
        }
        pcVar15 = acStack_270 + 348;
        if (uVar12 != 0 || pcVar7 != 0) {
            if (iVar5 == 1) {
                while (uVar12 >= 10) {
                    cVar3 = __umoddi3(uVar12, 10);
                    *--pcVar15 = cVar3 + '0';
                    uVar12 = __udivdi3(uVar12, 10);
                }
                *--pcVar15 = (char)uVar12 + '0';
            } else if (iVar5 == 0) {
                do {
                    lVar9 = (s32)(uVar12 & 7) + '0';
                    uVar12 >>= 3;
                    *--pcVar15 = (char)lVar9;
                } while (uVar12 != 0);
                if ((uVar20 & 1) != 0 && lVar9 != '0') {
                    *--pcVar15 = '0';
                }
            } else if (iVar5 == 2) {
                do {
                    *--pcVar15 = pcStack_bc[(u32)uVar12 & 0xF];
                    uVar12 >>= 4;
                } while (uVar12 != 0);
            } else {
                pcVar15 = D_001E73D8;
                pcVar6 = strlen(D_001E73D8);
                uVar19 = uVar20 & 0x84;
                goto LAB_0011bda0;
            }
        }
        uVar19 = uVar20 & 0x84;
        pcVar6 = (s32)((acStack_270 + 348) - pcVar15);

LAB_0011bda0:
        pcVar7 = (pcStack_c4 > pcVar6) ? pcStack_c4 : pcVar6;
        pcStack_c0 = (acStack_ff[0] == '\0') ? (pcVar7 + (s32)(uVar20 & 2)) : (pcVar7 + 1);
        if (uVar19 == 0 && (iVar5 = pcStack_dc - pcStack_c0, iVar5 > 0)) {
            while (iVar5 > 16) {
                piVar4[0] = (s32)D_001E7370;
                piVar4[1] = 16;
                piVar4 += 2;
                uio.resid += 16;
                uio.iovcnt += 1;
                if (uio.iovcnt > 7) {
                    if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                    piVar4 = aiStack_2b0;
                }
                iVar5 -= 16;
            }
            piVar4[0] = (s32)D_001E7370;
            piVar4[1] = iVar5;
            piVar4 += 2;
            uio.iovcnt += 1;
            uio.resid += iVar5;
            if (uio.iovcnt > 7) {
                if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                piVar4 = aiStack_2b0;
            }
        }
        if (acStack_ff[0] != '\0') {
            piVar4[0] = (s32)acStack_ff;
            piVar4[1] = 1;
            piVar4 += 2;
            uio.resid += 1;
            uio.iovcnt += 1;
            if (uio.iovcnt > 7) {
                if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                piVar4 = aiStack_2b0;
            }
        } else if ((uVar20 & 2) != 0) {
            cStack_110[0] = '0';
            cStack_110[1] = (char)lVar8;
            piVar4[0] = (s32)cStack_110;
            piVar4[1] = 2;
            piVar4 += 2;
            uio.resid += 2;
            uio.iovcnt += 1;
            if (uio.iovcnt > 7) {
                if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                piVar4 = aiStack_2b0;
            }
        }
        if (uVar19 == 0x80 && (iVar5 = pcStack_dc - pcStack_c0, iVar5 > 0)) {
            while (iVar5 > 16) {
                piVar4[0] = (s32)(D_001E736F + 0x11);
                piVar4[1] = 16;
                piVar4 += 2;
                uio.resid += 16;
                uio.iovcnt += 1;
                if (uio.iovcnt > 7) {
                    if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                    piVar4 = aiStack_2b0;
                }
                iVar5 -= 16;
            }
            piVar4[0] = (s32)(D_001E736F + 0x11);
            piVar4[1] = iVar5;
            piVar4 += 2;
            uio.iovcnt += 1;
            uio.resid += iVar5;
            if (uio.iovcnt > 7) {
                if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                piVar4 = aiStack_2b0;
            }
        }
        iVar5 = pcStack_c4 - pcVar6;
        if (iVar5 > 0) {
            while (iVar5 > 16) {
                piVar4[0] = (s32)(D_001E736F + 0x11);
                piVar4[1] = 16;
                piVar4 += 2;
                uio.resid += 16;
                uio.iovcnt += 1;
                if (uio.iovcnt > 7) {
                    if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                    piVar4 = aiStack_2b0;
                }
                iVar5 -= 16;
            }
            piVar4[0] = (s32)(D_001E736F + 0x11);
            piVar4[1] = iVar5;
            piVar4 += 2;
            uio.iovcnt += 1;
            uio.resid += iVar5;
            if (uio.iovcnt > 7) {
                if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                piVar4 = aiStack_2b0;
            }
        }
        if ((uVar20 & 0x100) == 0) {
            piVar4[0] = (s32)pcVar15;
            piVar4[1] = pcVar6;
            piVar4 += 2;
            uio.resid += pcVar6;
            uio.iovcnt += 1;
            if (uio.iovcnt > 7) {
                if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                piVar4 = aiStack_2b0;
            }
        } else {
#define EMIT_PRINT(ptr, len) do { \
            piVar4[0] = (s32)(ptr); \
            piVar4[1] = (s32)(len); \
            piVar4 += 2; \
            uio.resid += (s32)(len); \
            uio.iovcnt += 1; \
            if (uio.iovcnt > 7) { \
                if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c; \
                piVar4 = aiStack_2b0; \
            } \
        } while (0)
#define EMIT_PAD(howmany, with) do { \
            s32 _n = (howmany); \
            if (_n > 0) { \
                while (_n > 16) { \
                    EMIT_PRINT((with), 16); \
                    _n -= 16; \
                } \
                EMIT_PRINT((with), _n); \
            } \
        } while (0)
            if (lVar8 >= 0x66) {
                if (dpcmp(uStack_d0, 0) == 0) {
                    EMIT_PRINT(D_001E73F8, 1);
                    if (pcStack_f4 < iStack_f0 || (uVar20 & 1) != 0) {
                        EMIT_PRINT(D_001E7400, 1);
                        EMIT_PAD(iStack_f0 - 1, D_001E736F + 0x11);
                    }
                } else if (pcStack_f4 <= 0) {
                    EMIT_PRINT(D_001E73F8, 1);
                    EMIT_PRINT(D_001E7400, 1);
                    EMIT_PAD(-pcStack_f4, D_001E736F + 0x11);
                    EMIT_PRINT(pcVar15, iStack_f0);
                } else if (pcStack_f4 >= iStack_f0) {
                    EMIT_PRINT(pcVar15, iStack_f0);
                    EMIT_PAD(pcStack_f4 - iStack_f0, D_001E736F + 0x11);
                    if ((uVar20 & 1) != 0) {
                        EMIT_PRINT(D_001E7400, 1);
                    }
                } else {
                    EMIT_PRINT(pcVar15, pcStack_f4);
                    EMIT_PRINT(D_001E7400, 1);
                    EMIT_PRINT(pcVar15 + pcStack_f4, iStack_f0 - pcStack_f4);
                }
            } else {
                if (iStack_f0 > 1 || (uVar20 & 1) != 0) {
                    cStack_110[0] = *pcVar15++;
                    cStack_110[1] = '.';
                    EMIT_PRINT(cStack_110, 2);
                    if (dpcmp(uStack_d0, 0) != 0) {
                        EMIT_PRINT(pcVar15, iStack_f0 - 1);
                    } else {
                        EMIT_PAD(iStack_f0 - 1, D_001E736F + 0x11);
                    }
                } else {
                    EMIT_PRINT(pcVar15, 1);
                }
                EMIT_PRINT(auStack_2d0, iStack_c8);
            }
#undef EMIT_PAD
#undef EMIT_PRINT
        }
        if ((uVar20 & 4) != 0 && (iVar5 = pcStack_dc - pcStack_c0, iVar5 > 0)) {
            while (iVar5 > 16) {
                piVar4[0] = (s32)D_001E7370;
                piVar4[1] = 16;
                piVar4 += 2;
                uio.resid += 16;
                uio.iovcnt += 1;
                if (uio.iovcnt > 7) {
                    if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                    piVar4 = aiStack_2b0;
                }
                iVar5 -= 16;
            }
            piVar4[0] = (s32)D_001E7370;
            piVar4[1] = iVar5;
            piVar4 += 2;
            uio.iovcnt += 1;
            uio.resid += iVar5;
            if (uio.iovcnt > 7) {
                if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
                piVar4 = aiStack_2b0;
            }
        }
        iStack_e0 += (pcStack_dc > pcStack_c0) ? pcStack_dc : pcStack_c0;
        if (uio.resid != 0) {
            if (__sprint(iStack_e8, &uio) != 0) goto LAB_0011c99c;
        }
        uio.iovcnt = 0;
        piVar4 = aiStack_2b0;
        startPtr = pcStack_e4;
    }

LAB_0011c978:
    if (uio.resid != 0) {
        __sprint(iStack_e8, &uio);
    }
LAB_0011c99c:
    return (*(u16 *)(iStack_e8 + 0xC) & 0x40) ? -1 : iStack_e0;
}
