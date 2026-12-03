/* @orig func_001046A8 0x001046A8 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void _motionVectors(void *dst, u32 arg1, u32 *arg2, s32 arg3, s32 arg4, s32 arg5, u32 arg6, u32 arg7, s32 arg8, s32 arg9);
extern void _motionVector(void *dst, u32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
extern void _sendIpuCommand(u32 val);
extern void _waitIpuIdle(void);
extern u32  _ipuVdec(s32 arg0);
extern void _flushBuf(s32 arg0);
extern s32  _nextBit(s32 arg0);
extern void _Error(const char *msg);

/*
 * Global variables at 0x001Dxxxx
 */
extern s32 D_001DB708;
extern s32 D_001DB77C;
extern s32 D_001DB784;
extern s32 D_001DB788;
extern s32 D_001DB78C;
extern s32 D_001DB790;
extern s32 D_001DB798;
extern s32 D_001DB79C;
extern s32 D_001DB7A0;
extern s32 D_001DB7A4;
extern s32 D_001DB7AC;
extern s32 D_001DB7B4;
extern s32 D_001DB7B8;
extern s32 D_001DB83C;
extern s32 D_001DB840;
extern s32 D_001DBE78;
extern s32 D_001DBEB0;
extern u8  D_001DBBF8[];

/**
 * func_001046A8 (_decMB0)
 *
 * Decodes a macroblock header and triggers IPU/DMAC transfers according
 * to the MPEG decoding state flags.
 */
s32 _decMB0(u32 *pStatus, s32 *pMbType, s32 *pDctType, u32 *pMotion, u32 *pFieldSelect, u32 mbIndex) {
    volatile u32 * const IPU_CTRL = (volatile u32 *)0x10002010;
    volatile u32 * const DMAC_CHCR = (volatile u32 *)0x1000B000;
    volatile u32 * const DMAC_MADR = (volatile u32 *)0x1000B010;
    volatile u32 * const DMAC_QWC  = (volatile u32 *)0x1000B020;

    u32 status;
    s32 mbType;
    s32 s3_val;
    s32 s4_val;
    s32 s7_val;
    s32 fp_val;
    s32 dctType;

    *IPU_CTRL = (*IPU_CTRL & 0xF8FFFFFF) | ((u32)D_001DB77C << 24);

    status = _ipuVdec(1);
    *pStatus = status;

    if (status == 0) {
        _Error((const char *)0x001E6060);
        D_001DB708 = 1;
        return 0;
    }

    if ((status & 0xC) != 0) {
        if (D_001DB7AC != 3 || D_001DB7B4 == 0) {
            *pMbType = _nextBit(2);
        } else {
            *pMbType = 2;
        }
    } else {
        if ((status & 1) != 0 && D_001DB7B8 != 0) {
            *pMbType = (D_001DB7AC == 3) ? 2 : 1;
        }
    }

    mbType = *pMbType;
    if (D_001DB7AC == 3) {
        s3_val = (mbType == 1) ? 2 : 1;
        s4_val = (mbType == 2) ? 1 : 0;
    } else {
        s4_val = 0;
        s3_val = (mbType == 2) ? 2 : 1;
    }

    fp_val = (mbType == 3) ? 1 : 0;
    s7_val = (s4_val == 0 && D_001DB7AC == 3) ? 1 : 0;

    if (D_001DB7AC == 3 && D_001DB7B4 == 0 && (*pStatus & 3) != 0) {
        dctType = _nextBit(1);
    } else {
        dctType = 0;
    }
    *pDctType = dctType;

    if ((*pStatus & 0x10) != 0) {
        D_001DB840 = _nextBit(5);
    }

    if ((*pStatus & 8) != 0 || ((*pStatus & 1) != 0 && D_001DB7B8 != 0)) {
        if (D_001DBEB0 != 0) {
            _motionVectors(pMotion, mbIndex, pFieldSelect, 0, s3_val, s4_val, D_001DB798 - 1, D_001DB79C - 1, fp_val, s7_val);
        } else {
            _motionVector(pMotion, mbIndex, D_001DB788 - 1, D_001DB788 - 1, 0, 0, D_001DB784);
        }
    }

    if (D_001DB708 != 0) {
        return 0;
    }

    if ((*pStatus & 4) != 0) {
        if (D_001DBEB0 != 0) {
            _motionVectors(pMotion, mbIndex, pFieldSelect, 1, s3_val, s4_val, D_001DB7A0 - 1, D_001DB7A4 - 1, 0, s7_val);
        } else {
            _motionVector(pMotion + 2, mbIndex, D_001DB790 - 1, D_001DB790 - 1, 0, 0, D_001DB78C);
        }
    }

    if (D_001DB708 != 0) {
        return 0;
    }

    if ((*pStatus & 1) != 0 && D_001DB7B8 != 0) {
        _flushBuf(1);
    }

    if ((*pStatus & 3) != 0) {
        u8 *base = &D_001DBBF8[0];
        u32 *block = (u32 *)(base + D_001DBE78 * 0x140);
        *DMAC_MADR = (block[1] & 0x0FFFFFFF) | 0x80000000;
        *DMAC_QWC  = 0x30;
        *DMAC_CHCR = 0x100;
        _waitIpuIdle();
        _sendIpuCommand(((*pStatus & 1) << 27) |
                      ((u32)D_001DB840 << 16) |
                      ((u32)D_001DB83C << 26) |
                      0x20000000 |
                      ((u32)*pDctType << 25));
    } else {
        u8 *base = &D_001DBBF8[0];
        u32 *block = (u32 *)(base + D_001DBE78 * 0x140);
        block[0x4F] = 1;
    }

    D_001DB83C = 0;
    if (D_001DB708 != 0) {
        return 0;
    }

    if ((*pStatus & 1) == 0) {
        D_001DB83C = 1;
    }
    if ((*pStatus & 1) != 0 && D_001DB7B8 == 0) {
        pMotion[5] = 0;
        pMotion[4] = 0;
        pMotion[1] = 0;
        pMotion[0] = 0;
        pMotion[7] = 0;
        pMotion[6] = 0;
        pMotion[3] = 0;
        pMotion[2] = 0;
    }

    if (D_001DB77C == 2) {
        if ((*pStatus & 9) == 0) {
            pMotion[0] = 0;
            pMotion[4] = 0;
            pMotion[5] = 0;
            if (D_001DB7AC == 3) {
                pMotion[1] = 0;
                *pMbType = 2;
            } else {
                *pMbType = 1;
                *pFieldSelect = (D_001DB7AC == 2) ? 1 : 0;
            }
            return 1;
        }
    }

    return 1;
}
