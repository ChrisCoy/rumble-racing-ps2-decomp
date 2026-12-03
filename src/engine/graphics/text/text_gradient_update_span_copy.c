/* @orig func_0019FA80 0x0019FA80 */
#include "ps2types.h"

typedef struct {
    f32 min;
    f32 max;
    f32 inv_range;
} Range;

/* Computes and stores the reciprocal of (max - min). */
void text_gradient_update_span_copy(Range *range) {
    f32 diff = range->max - range->min;
    range->inv_range = 1.0f / diff;
}
