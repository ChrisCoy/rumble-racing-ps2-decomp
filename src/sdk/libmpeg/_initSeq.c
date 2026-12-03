/* @orig func_001081C8 0x001081C8 */
#include "ps2types.h"

extern void mpeg_demux_restore_pos(void *a0); /* func_001077E0 */
extern void *_alalcAlloc(void *a0, u32 a1, s32 a2); /* func_001077F0 */
extern void _initRefImages(void *a0, void *a1, void *a2, void *a3,
                          void *t0, void *t1, void *t2, void *t3,
                          u64 s0, u64 s1, u64 s2, u64 s3);
extern void _RefImageInit(void *a0, s32 a1, s32 a2); /* func_00108050 */

extern s32 D_001DBEB0;
extern s32 D_001DB7AC;
extern s32 D_001DB7B4;
extern s32 D_001DB76C;
extern s32 D_001DB748;
extern s32 D_001DB74C;
extern s32 D_001DB7C8;
extern s32 D_001DB720;
extern s32 D_001DB724;
extern s32 D_001DB728;
extern s32 D_001DB72C;
extern s32 D_001DB70C;
extern s32 D_001DB710;
extern s32 D_001DB714;
extern s32 D_001DB718;

extern u8 D_001DB850[];
extern u8 D_001DB8B8[];
extern u8 D_001DB920[];
extern u8 D_001DB988[];
extern u8 D_001DB9F0[];
extern u8 D_001DBA58[];
extern u8 D_001DBAC0[];
extern u8 D_001DBB28[];
extern u8 D_001DBB90[];

void _initSeq(u8 *ctx) {
    s32 flag = D_001DBEB0;
    u8 *s8 = *(u8 **)(ctx + 0x40);
    s32 w_mb, h_mb, w_px, h_px;

    if (flag == 0) {
        D_001DB7AC = 3;
        D_001DB7B4 = 1;
        D_001DB76C = 5;
        D_001DB748 = 1;
        D_001DB74C = 1;
        D_001DB7C8 = 1;
    }

    w_mb = (D_001DB720 + 15) >> 4;
    D_001DB728 = w_mb;

    if (flag != 0 && D_001DB748 == 0) {
        h_mb = ((D_001DB724 + 31) >> 5) << 1;
    } else {
        h_mb = (D_001DB724 + 15) >> 4;
    }
    D_001DB72C = h_mb;

    w_px = D_001DB728 << 4;
    h_px = D_001DB72C << 4;
    D_001DB70C = w_px;
    D_001DB710 = h_px;

    if (w_px == *(s32 *)(ctx + 0) && h_px == *(s32 *)(ctx + 4)) {
        return;
    }

    *(s32 *)(ctx + 4) = h_px;
    *(s32 *)(ctx + 0) = w_px;
    D_001DB714 = w_px >> 1;
    D_001DB718 = h_px >> 1;

    {
        u32 buf_sz = ((u32)(w_px * (h_px * 384))) >> 8;
        void *p0, *p1, *p2;

        mpeg_demux_restore_pos(s8 + 0x108);
        p0 = _alalcAlloc(s8 + 0x108, buf_sz, 64);
        *(void **)(s8 + 0xFC) = p0;
        p1 = _alalcAlloc(s8 + 0x108, buf_sz, 64);
        *(void **)(s8 + 0x100) = p1;
        p2 = _alalcAlloc(s8 + 0x108, buf_sz, 64);
        *(void **)(s8 + 0x104) = p2;

        _initRefImages(D_001DB850, D_001DB8B8, D_001DB920, D_001DB988,
                      D_001DB9F0, D_001DBA58, D_001DBAC0, D_001DBB28,
                      (u64)(u32)D_001DBB90, (u64)(u32)p0, (u64)(u32)p1, (u64)(u32)p2);
    }

    _RefImageInit(D_001DB850, D_001DB70C, D_001DB710);
    _RefImageInit(D_001DB8B8, D_001DB70C, D_001DB710);
    _RefImageInit(D_001DB920, D_001DB70C, D_001DB710);
    _RefImageInit(D_001DB988, D_001DB70C, D_001DB710 / 2);
    _RefImageInit(D_001DB9F0, D_001DB70C, D_001DB710 / 2);
    _RefImageInit(D_001DBA58, D_001DB70C, D_001DB710 / 2);
    _RefImageInit(D_001DBAC0, D_001DB70C, D_001DB710 / 2);
    _RefImageInit(D_001DBB28, D_001DB70C, D_001DB710 / 2);
    _RefImageInit(D_001DBB90, D_001DB70C, D_001DB710 / 2);
}
