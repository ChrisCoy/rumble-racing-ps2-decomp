/* @orig func_0012B080 0x0012B080 */
#include "ps2types.h"

typedef struct {
    f32 start;
    f32 end;
    f32 inv_span;
} Range;

/* Computes and stores the reciprocal of a range's span (1 / (end - start)). */
void text_gradient_update_span(Range *range) {
    f32 end = range->end;
    f32 start = range->start;
    range->inv_span = 1.0f / (end - start);
}
