/* @orig func_00120C40 0x00120C40 */
#include "ps2types.h"

/* The heap's range table lives in $gp slots. The table pointer is a plain load; the two indices are volatile GP32 reads. */
#define HEAP_RANGES      (*(s32 **)(ps2_gp - 0x2750)) /* g_heap_ranges */
#define HEAP_RANGE_COUNT GP32(-0x2754)                /* g_heap_range_count */
#define HEAP_ROVER_INDEX GP32(-0x2758)                /* g_heap_rover_index */

/**
 * heap_find_range_first_fit_fwd - first free range of at least `min_span` bytes, scanning forward.
 * Free ranges are the [start, end) word pairs at ODD indices of g_heap_ranges (1, 3, ...). The scan runs from
 * g_heap_rover_index up to g_heap_range_count, then wraps to index 1 and runs up to the rover.
 * Returns the index of the range's start word, or -1 when no range is big enough. Used by heap_alloc mode 2.
 * @orig func_00120C40
 */
s32 heap_find_range_first_fit_fwd(s32 min_span) {
    s32 rover = (s32)HEAP_ROVER_INDEX;
    s32 *ranges = HEAP_RANGES;
    s32 last = (s32)HEAP_RANGE_COUNT;
    s32 idx = rover;
    s32 *range = ranges + idx;
    while (idx < last) {
        if (range[1] - range[0] >= min_span) {
            return idx;
        }
        range += 2;
        idx += 2;
    }
    range = ranges + 1;
    idx = 1;
    while (idx < rover) {
        if (range[1] - range[0] >= min_span) {
            return idx;
        }
        range += 2;
        idx += 2;
    }
    return -1;
}
