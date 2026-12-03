/* @orig func_001211C0 0x001211C0 */
#include "ps2types.h"

/* The heap's range table lives in $gp slots; here both are read as volatile words (the table pointer is cast). */
#define HEAP_RANGES      GP32(-0x2750) /* g_heap_ranges */
#define HEAP_RANGE_COUNT GP32(-0x2754) /* g_heap_range_count */

/**
 * heap_find_range_by_addr - binary search of the sorted boundary table g_heap_ranges.
 * Searches indices 0 .. g_heap_range_count - 1 for the slot containing `addr`: returns the lower index of the
 * pair of neighbouring boundaries around it (the upper one when `addr` is at or past the last boundary).
 * Only caller: heap_free, which uses it to find where a freed block sits relative to the free ranges.
 * @orig func_001211C0
 */
s32 heap_find_range_by_addr(s32 addr) {
    s32 hi = (s32)HEAP_RANGE_COUNT - 1;
    const s32 *table = (const s32 *)HEAP_RANGES;
    s32 lo = 0;
    while ((hi - lo) >= 2) {
        s32 mid = (lo + hi) / 2;
        if (addr < table[mid]) {
            hi = mid;
        } else {
            lo = mid;
        }
    }
    return (addr < table[hi]) ? lo : hi;
}
