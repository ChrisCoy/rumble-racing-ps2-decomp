#include "ps2types.h"

extern u32 **D_001F1EBC; /* 'Trck' chunk -> 'Curv' table */

/* Returns the number of spline points in the active track's 'Curv' table. */
u32 track_curve_get_count(void)
{
    return (*D_001F1EBC)[2];
}
