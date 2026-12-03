#include "ps2types.h"

extern char *D_001EDB30[]; /* ["Total:", "Best:", "Left:", "Lap:"] */

/* Returns the HUD timer label string for `index` (0="Total:", 1="Best:", 2="Left:", 3="Lap:"). */
char *hud_get_timer_label(u32 index)
{
    return D_001EDB30[index & 0xffu];
}
