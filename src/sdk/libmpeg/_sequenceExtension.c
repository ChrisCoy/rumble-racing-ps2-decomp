/* @orig func_001086B8 0x001086B8 */
#include "ps2types.h"

/*
 * func_001086B8 - _sequenceExtension
 *
 * Decodes MPEG sequence extension header fields from bitstream calls
 * and updates global video/sequence state variables.
 */

extern void _ipuSetMPEG1(s32 mpeg1);
extern u32 _nextBit(s32 bits);
extern void _Error(const char *msg);

extern s32 D_001DBEB0;
extern u32 D_001DB74C;
extern u32 D_001DB744;
extern u32 D_001DB748;
extern u32 D_001DB758;
extern u32 D_001DB754;
extern u32 D_001DB750;
extern u32 D_001DB720;
extern u32 D_001DB724;
extern u32 D_001DB738;
extern u32 D_001DB73C;
extern char D_001E6250[];
extern char D_001E6278[];

void _sequenceExtension(void) {
    u32 ext1;
    u32 ext2;
    u32 horiz_ext;
    u32 vert_ext;
    u32 profile_level;
    u32 progressive;
    u32 chroma_format;
    u32 bit_rate_ext;

    D_001DBEB0 = 1;
    _ipuSetMPEG1(0);

    ext1 = _nextBit(0x1c);

    horiz_ext = (ext1 >> 1) & 0xfff;
    profile_level = (ext1 >> 17) & 3;
    vert_ext = (ext1 >> 13) & 3;
    chroma_format = (ext1 >> 15) & 3;

    D_001DB74C = profile_level;
    if (profile_level != 1) {
        _Error(D_001E6250);
    }

    D_001DB744 = ext1 >> 20;
    progressive = (ext1 >> 19) & 1;
    D_001DB748 = progressive;

    ext2 = _nextBit(0x10);

    D_001DB758 = ext2 & 0x1f;
    D_001DB754 = (ext2 >> 5) & 3;
    D_001DB750 = (ext2 >> 7) & 1;

    if (D_001DB744 != 0x48 && D_001DB744 != 0x58) {
        _Error(D_001E6278);
    }

    bit_rate_ext = ext2 >> 8;

    D_001DB720 = (chroma_format << 12) | (D_001DB720 & 0xfff);
    D_001DB724 = (vert_ext << 12) | (D_001DB724 & 0xfff);
    D_001DB738 += (horiz_ext << 18);
    D_001DB73C += (bit_rate_ext << 10);
}
