#include "ps2types.h"

extern f32 D_001ECDF8; /* global UI fade/alpha multiplier */

/* Clamps `alpha` to [0.0, 1.0] and stores it in D_001ECDF8. */
void ui_set_global_alpha(f32 alpha)
{
    if (alpha < 0.0f) {
        alpha = 0.0f;
    } else if (alpha > 1.0f) {
        alpha = 1.0f;
    }
    D_001ECDF8 = alpha;
}
