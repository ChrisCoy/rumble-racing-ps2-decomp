/* @orig func_00107210 0x00107210 */
#include "ps2types.h"

/*
 * sceMpegCreate - Initializes MPEG decoder context and internal buffers.
 */

extern void mpeg_init_ring_bounds(u32 *dst, u32 val1, u32 val2); /* func_001077B8 */
extern s32 _alalcAlloc(void *ptr, s32 val1, s32 val2); /* func_001077F0 */
extern void _clearOnce(void); /* func_00107DC0 */
extern void sceMpegReset(void *ctx); /* func_001075C8 */
extern s32 sceMpegClearRefBuff(void); /* func_00107608 */
extern s32 mpeg_demux_save_pos(void *ptr); /* func_001077D0 */
extern void _Error(const char *msg); /* func_00107F20 */

extern u8 D_00108900[];
extern u8 D_00108910[];
extern void *D_001DB5E4;
extern void *D_001DB600;
extern void *D_001DB604;
extern void *D_001DB608;
extern void *D_001DB60C;
extern void *D_001DB610;
extern void *D_001DB614;
extern void *D_001DB618;
extern void *D_001DB61C;
extern void *D_001DB620;
extern u8 D_001DB850[];
extern u8 D_001DB8B8[];
extern u8 D_001DB920[];
extern u8 D_001DB988[];
extern u8 D_001DB9F0[];
extern u8 D_001DBA58[];
extern u8 D_001DBAC0[];
extern u8 D_001DBB28[];
extern u8 D_001DBB90[];
extern char D_001E6160[];

s32 sceMpegCreate(void *mp, u32 work, u32 work_size)
{
    u32 aligned_work;
    u32 rem_size;
    u8 *work_ptr;
    u32 *mp32;
    u64 *mp64;
    s32 res;

    aligned_work = (work + 3) & ~3;
    rem_size = work_size - (aligned_work - work);

    if (rem_size < 0x118) {
        _Error(D_001E6160);
        return 0;
    }

    work_ptr = (u8 *)aligned_work;
    mp32 = (u32 *)mp;
    mp64 = (u64 *)mp;

    mp32[16] = aligned_work;
    mpeg_init_ring_bounds((u32 *)(work_ptr + 0x108), aligned_work + 0x118, rem_size - 0x118);

    mp32[0] = 0;
    mp32[1] = 0;
    mp32[2] = 0;
    mp64[2] = (u64)-1;
    mp64[3] = (u64)-1;
    mp64[4] = 0;
    mp64[5] = (u64)-1;
    mp64[6] = (u64)-1;
    mp64[7] = 0;

    *(u32 *)(work_ptr + 0xB4) = 0;
    *(u32 *)(work_ptr + 0xB8) = 0;
    *(u32 *)(work_ptr + 0xBC) = 0;
    *(u32 *)(work_ptr + 0xC0) = 0;
    *(u32 *)(work_ptr + 0xC4) = 0;
    *(u32 *)(work_ptr + 0xC8) = 0;
    *(u32 *)(work_ptr + 0xCC) = 0;
    *(u32 *)(work_ptr + 0xD0) = 0;
    *(u32 *)(work_ptr + 0xD4) = 0;
    *(u32 *)(work_ptr + 0xD8) = 0;
    *(u32 *)(work_ptr + 0xDC) = 0;
    *(u32 *)(work_ptr + 0xE0) = 0;
    *(u32 *)(work_ptr + 0xE4) = 0;
    *(u32 *)(work_ptr + 0xE8) = 0;
    *(u32 *)(work_ptr + 0xF8) = 0;
    *(u32 *)(work_ptr + 0x0C) = 0;
    *(u32 *)(work_ptr + 0x14) = 0;
    *(u32 *)(work_ptr + 0x2C) = 0;
    *(u32 *)(work_ptr + 0x34) = 0;
    *(u32 *)(work_ptr + 0x3C) = 0;

    *(u64 *)(work_ptr + 0xF0) = (u64)-1;
    *(void **)(work_ptr + 0x1C) = D_00108900;
    *(void **)(work_ptr + 0x24) = D_00108910;

    res = _alalcAlloc(work_ptr + 0x108, 0x600, 8);

    *(u32 *)(work_ptr + 0x48) = 0;
    *(u32 *)(work_ptr + 0xFC) = 0;
    *(u32 *)(work_ptr + 0x100) = 0;
    *(u32 *)(work_ptr + 0x104) = 0;
    *(u32 *)(work_ptr + 0x70) = 0;
    *(u64 *)(work_ptr + 0x78) = 0;
    *(u64 *)(work_ptr + 0x88) = 0;
    *(u32 *)(work_ptr + 0x90) = 0;
    *(u32 *)(work_ptr + 0xAC) = 0;
    *(s32 *)(work_ptr + 0x9C) = -1;
    *(s32 *)(work_ptr + 0x44) = res;
    *(u32 *)(work_ptr + 0xB0) = 1;

    D_001DB5E4 = mp;

    *(s32 *)(work_ptr + 0x80) = -1;
    *(s32 *)(work_ptr + 0x94) = -1;
    *(s32 *)(work_ptr + 0x98) = -1;

    _clearOnce();
    sceMpegReset(mp);
    sceMpegClearRefBuff();

    D_001DB600 = D_001DB850;
    D_001DB614 = D_001DBA58;
    D_001DB618 = D_001DBAC0;
    D_001DB61C = D_001DBB28;
    D_001DB620 = D_001DBB90;
    D_001DB604 = D_001DB8B8;
    D_001DB608 = D_001DB920;
    D_001DB60C = D_001DB988;
    D_001DB610 = D_001DB9F0;

    return mpeg_demux_save_pos(work_ptr + 0x108);
}
