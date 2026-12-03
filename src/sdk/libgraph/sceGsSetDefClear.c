/* @orig func_00100828 0x00100828 */
#include "ps2types.h"

/* sceGsSetDefClear: builds 6-qword GS clear packet (note 8-byte stack slots for args 9..11). */
s32 sceGsSetDefClear(void *packet, s16 ztest, s16 x, s16 y, s16 w, s16 h, u8 r, u8 g, u64 b_arg, u64 a_arg, u64 z_arg) {
    u64 *p = (u64 *)packet;
    s32 x0 = (s32)x << 4;
    s32 y0 = (s32)y << 4;
    s32 x1 = ((s32)x + (s32)w) << 4;
    s32 y1 = ((s32)y + (s32)h) << 4;
    u64 b = b_arg & 0xffu;
    u64 a = a_arg & 0xffu;
    u64 z = z_arg & 0xffffffffu;
    u64 rgbaq = ((u64)0xfe00u << 46) | ((u64)r) | ((u64)g << 8) | (b << 16) | (a << 24);
    u64 xyz0 = ((u64)(u32)x0) | ((u64)(u32)y0 << 16) | (z << 32);
    u64 xyz1 = ((u64)(u32)x1) | ((u64)(u32)y1 << 16) | (z << 32);

    p[0]  = 0x00030000ULL;
    p[1]  = 0x47ULL;
    p[2]  = 6ULL;
    p[3]  = 0ULL;
    p[4]  = rgbaq;
    p[5]  = 1ULL;
    p[6]  = xyz0;
    p[7]  = 5ULL;
    p[8]  = xyz1;
    p[9]  = 5ULL;
    if (ztest != 0) {
        p[10] = (((u64)((u32)ztest & 3u)) << 17) | 0x00010000ULL;
    } else {
        p[10] = 0x00030000ULL;
    }
    p[11] = 0x47ULL;
    ps2_sync_l();
    return 6;
}
