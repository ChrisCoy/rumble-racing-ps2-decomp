/* @orig func_00108070 0x00108070 */
#include "ps2types.h"

/* Forward declarations of callees */
extern u32 _sendIpuCommand(u32);
extern void _waitIpuIdle(void);
extern u32 _nextBit(u32);
extern void _extensionAndUserData(void);
extern void mpeg_demux_restore_pos(void *);
extern u32 _alalcAlloc(void *, u32, u32);
extern void _Error(u32);
extern void _RefImageInit(void *, s32, s32);
extern void _initRefImages(void *, void *, void *, void *, void *, void *, void *, void *, void *, u32, u32, u32);
extern void _setDefaultQM(u32, u32);

/* Global variables (0x001E0000 base) */
extern s32 *D_001DB5E4;
extern s32 D_001DB70C;
extern s32 D_001DB710;
extern s32 D_001DB714;
extern s32 D_001DB718;
extern s32 D_001DB720;
extern s32 D_001DB724;
extern s32 D_001DB728;
extern s32 D_001DB72C;
extern s32 D_001DB730;
extern s32 D_001DB734;
extern s32 D_001DB738;
extern s32 D_001DB73C;
extern s32 D_001DB740;
extern s32 D_001DB748;
extern s32 D_001DB74C;
extern s32 D_001DB76C;
extern s32 D_001DB7AC;
extern s32 D_001DB7B4;
extern s32 D_001DB7C8;
extern s32 D_001DBEA0;
extern s32 D_001DBEA4;
extern s32 D_001DBEB0;

extern u8 D_001DB850[];
extern u8 D_001DB8B8[];
extern u8 D_001DB920[];
extern u8 D_001DB988[];
extern u8 D_001DB9F0[];
extern u8 D_001DBA58[];
extern u8 D_001DBAC0[];
extern u8 D_001DBB28[];
extern u8 D_001DBB90[];

/*
 * _sequenceHeader: Parses MPEG/video sequence header parameters, computes
 * frame/macroblock dimensions, configures buffers, and initializes picture decoders.
 */
void _sequenceHeader(void) {
    u32 val;
    s32 mb_width;
    s32 mb_height;
    s32 width;
    s32 height;
    s32 *ctx;
    u8 *sub_ctx;

    *(u32 *)(*(s32 *)((u8 *)D_001DB5E4 + 0x40) + 0xD4) = 0;

    val = _nextBit(0x20);
    D_001DB734 = val & 0xF;
    D_001DB730 = (val >> 4) & 0xF;
    D_001DB720 = val >> 20;
    D_001DB724 = (val >> 8) & 0xFFF;

    if (D_001DB724 >= 0xAF1) {
        _Error(0x1E6238);
    }

    val = _nextBit(0x1E);
    D_001DB740 = val & 1;
    D_001DB73C = (val >> 1) & 0x3FF;
    D_001DB738 = val >> 12;

    val = _nextBit(1);
    D_001DBEA0 = val;
    if (val != 0) {
        _waitIpuIdle();
        _sendIpuCommand(0x50000000);
        _waitIpuIdle();
    } else {
        _setDefaultQM(0x50000000, 0x1DB680);
    }

    val = _nextBit(1);
    D_001DBEA4 = val;
    if (val != 0) {
        _waitIpuIdle();
        _sendIpuCommand(0x58000000);
        _waitIpuIdle();
    } else {
        _setDefaultQM(0x58000000, 0x1DB6C0);
    }

    _extensionAndUserData();

    ctx = D_001DB5E4;
    sub_ctx = *(u8 **)((u8 *)ctx + 0x40);

    if (D_001DBEB0 == 0) {
        D_001DB7AC = 3;
        D_001DB7B4 = 1;
        D_001DB76C = 5;
        D_001DB748 = 1;
        D_001DB74C = 1;
        D_001DB7C8 = 1;
    }

    mb_width = (D_001DB720 + 0xF) >> 4;
    D_001DB728 = mb_width;

    if (D_001DBEB0 != 0 && D_001DB748 == 0) {
        mb_height = ((D_001DB724 + 0x1F) >> 5) << 1;
    } else {
        mb_height = (D_001DB724 + 0xF) >> 4;
    }
    D_001DB72C = mb_height;

    width = mb_width << 4;
    height = mb_height << 4;
    D_001DB70C = width;
    D_001DB710 = height;

    if (width == ctx[0] && height == ctx[1]) {
        return;
    }

    ctx[1] = height;
    ctx[0] = width;
    D_001DB714 = width >> 1;
    D_001DB718 = height >> 1;

    {
        u8 *alloc_base = sub_ctx + 0x108;
        u32 alloc_size;

        // Mult/srl sequence matching original R5900 pipeline: (0x180 * width * height) >> 8
        alloc_size = (u32)((s64)(width * 0x180) * height) >> 8;

        mpeg_demux_restore_pos(alloc_base);
        *(u32 *)(sub_ctx + 0xFC) = _alalcAlloc(alloc_base, alloc_size, 0x40);
        *(u32 *)(sub_ctx + 0x100) = _alalcAlloc(alloc_base, alloc_size, 0x40);
        *(u32 *)(sub_ctx + 0x104) = _alalcAlloc(alloc_base, alloc_size, 0x40);
    }

    _initRefImages(
        D_001DB850,
        D_001DB8B8,
        D_001DB920,
        D_001DB988,
        D_001DB9F0,
        D_001DBA58,
        D_001DBAC0,
        D_001DBB28,
        D_001DBB90,
        *(u32 *)(sub_ctx + 0xFC),
        *(u32 *)(sub_ctx + 0x100),
        *(u32 *)(sub_ctx + 0x104)
    );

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
