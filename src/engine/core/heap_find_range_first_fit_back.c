/* @orig func_00120CE0 0x00120CE0 */
#include "ps2types.h"

/* The heap's range table lives in $gp slots. The table pointer is a plain load; the two indices are volatile GP32 reads. */
#define HEAP_RANGES      (*(s32 **)(ps2_gp - 0x2750)) /* g_heap_ranges */
#define HEAP_RANGE_COUNT GP32(-0x2754)                /* g_heap_range_count */
#define HEAP_ROVER_INDEX GP32(-0x2758)                /* g_heap_rover_index */

/**
 * heap_find_range_first_fit_back - first free range of at least `min_span` bytes, scanning backward.
 * Free ranges are the [start, end) word pairs at ODD indices of g_heap_ranges. The scan runs from
 * (g_heap_rover_index - 2) down to index 1, then from (g_heap_range_count - 2) down to the rover.
 * Returns the index of the range's start word, or -1 when no range is big enough. Used by heap_alloc mode 1.
 * @orig func_00120CE0
 */
s32 heap_find_range_first_fit_back(s32 min_span) {
    s32 rover = (s32)HEAP_ROVER_INDEX;
    s32 *ranges = HEAP_RANGES;
    s32 i;
    for (i = rover - 2; i > 0; i -= 2) {
        s32 *range = &ranges[i];
        if (range[1] - range[0] >= min_span) {
            return i;
        }
    }
    for (i = (s32)HEAP_RANGE_COUNT - 2; i >= rover; i -= 2) {
        s32 *range = &ranges[i];
        if (range[1] - range[0] >= min_span) {
            return i;
        }
    }
    return -1;
}
