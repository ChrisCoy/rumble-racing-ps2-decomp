/* @orig func_00120D80 0x00120D80 */
#include "ps2types.h"

/* The heap's range table lives in $gp slots. The table pointer is a plain load; the two indices are volatile GP32 reads. */
#define HEAP_RANGES      (*(s32 **)(ps2_gp - 0x2750)) /* g_heap_ranges */
#define HEAP_RANGE_COUNT GP32(-0x2754)                /* g_heap_range_count */
#define HEAP_ROVER_INDEX GP32(-0x2758)                /* g_heap_rover_index */

/**
 * heap_find_range_best_fit_back - best-fit free range for `min_span` bytes, scanning backward.
 * Free ranges are the [start, end) word pairs at ODD indices of g_heap_ranges. An exact fit returns at once;
 * otherwise the smallest span >= min_span wins (later, i.e. lower, indices win ties). The scan runs from
 * (g_heap_rover_index - 2) down to index 1, then from (g_heap_range_count - 2) down to the rover.
 * Returns the index of the range's start word, or -1 when nothing fits. Used by heap_alloc mode 4.
 *
 * The original keeps the running best with an R5900 conditional move (movn/movz, raw words 0x70a03e28 and
 * 0x71001628 in the disassembly); the C below is the equivalent select.
 * @orig func_00120D80
 */
s32 heap_find_range_best_fit_back(s32 min_span) {
    s32 best_idx = -1;
    s32 best_span = 0x40000000;
    s32 idx;
    s32 *ranges = HEAP_RANGES;
    s32 rover = (s32)HEAP_ROVER_INDEX;
    s32 last = (s32)HEAP_RANGE_COUNT;
    s32 *range;
    s32 span;
    idx = rover - 2;
    range = &ranges[idx];
    for (; idx > 0; idx -= 2, range -= 2) {
        span = range[1] - range[0];
        if (span == min_span) {
            return idx;
        }
        if (span >= min_span && span <= best_span) {
            best_span = span;
            best_idx = idx;
        }
    }
    idx = last - 2;
    range = &ranges[idx];
    for (; idx >= rover; idx -= 2, range -= 2) {
        span = range[1] - range[0];
        if (span == min_span) {
            return idx;
        }
        if (span >= min_span && span <= best_span) {
            best_span = span;
            best_idx = idx;
        }
    }
    return best_idx;
}
