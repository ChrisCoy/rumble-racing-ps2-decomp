/* @orig func_00105DC0 0x00105DC0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 _nextBit(s32);
extern void _waitIpuIdle(void);
extern void _sendIpuCommand(u32);
extern void _Error(void *);

/*
 * Globals:
 * 0x1E0000 - 0x4160 = 0x001DBEA0
 * 0x1E0000 - 0x415C = 0x001DBEA4
 * 0x1E0000 + 0x6080 = 0x001E6080
 * 0x1E0000 + 0x60A8 = 0x001E60A8
 */
extern s32 D_001DBEA0;
extern s32 D_001DBEA4;
extern u8 D_001E6080[];
extern u8 D_001E60A8[];

/*
 * func_00105DC0 (_quantMatrixExtension)
 * Parses/reads MPEG-2 quantization matrix extension data bitstream flags and matrices.
 */
void _quantMatrixExtension(void) {
    s32 val;

    val = _nextBit(1);
    D_001DBEA0 = val;
    if (val != 0) {
        _waitIpuIdle();
        _sendIpuCommand(0x50000000);
        _waitIpuIdle();
    }

    val = _nextBit(1);
    D_001DBEA4 = val;
    if (val != 0) {
        _waitIpuIdle();
        _sendIpuCommand(0x58000000);
        _waitIpuIdle();
    }

    if (_nextBit(1) != 0) {
        _Error(D_001E6080);
    }

    if (_nextBit(1) != 0) {
        _Error(D_001E60A8);
    }
}
