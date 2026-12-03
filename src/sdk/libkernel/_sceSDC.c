/* @orig func_00109BB8 0x00109BB8 */
#include "ps2types.h"

/*
 * D-cache writeback-invalidate of an address range: walks all 64 D-cache lines x 2 ways by index; for each line
 * it loads the tag (`cache 0x10` Index Load Tag, then `mfc0 TagLo`) and, when the line's address
 * (tag & 0xFFFFF000) + index lies in [start, end], issues `cache 0x14` (Index Writeback Invalidate) on it.
 * The loop and the cache ops (__builtin_mips_cache) are C; only `sync` and `mfc0 TagLo` are inline asm.
 */
#define SYNC() __asm__ volatile("sync" ::: "memory") /* no builtin: __sync_synchronize() emits nothing on r5900 */
/* cache ops through GCC's MIPS builtin; TagLo has no builtin (mfc0) */
#define DC_TAG(way, idx, out) \
    do { SYNC(); __builtin_mips_cache(0x10, (void *)((idx) + (way))); SYNC(); \
         __asm__ volatile("mfc0 %0,$28" : "=r"(out) :: "memory"); } while (0)
#define DC_OP(way, idx) do { SYNC(); __builtin_mips_cache(0x14, (void *)((idx) + (way))); SYNC(); } while (0)

void _sceSDC(u32 start, u32 end)
{
    s32 idx;
    u32 tag;

    for (idx = 0; idx < 4096; idx += 64) {
        DC_TAG(0, idx, tag);
        tag = (tag & 0xFFFFF000U) + (u32)idx;
        if (!(tag < start) && !(end < tag)) {
            DC_OP(0, idx);
        }
        SYNC();
        DC_TAG(1, idx, tag);
        tag = (tag & 0xFFFFF000U) + (u32)idx;
        if (!(tag < start) && !(end < tag)) {
            DC_OP(1, idx);
        }
        SYNC();
    }
}
