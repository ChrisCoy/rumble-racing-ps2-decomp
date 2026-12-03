/* @orig func_001697C0 0x001697C0 */
#include "ps2types.h"

extern u32 D_001F2430[4];
extern u32 D_001F2440[4];

/**
 * Initializes the static VIF UNPACK (0x6C918000) and MSCNT (0x17000000) header
 * quadwords in D_001F2440 and D_001F2430 for scene item submission.
 *
 * @orig func_001697C0
 */
void gfx_scene_item_init_tags(void)
{
    D_001F2440[0] = 0;
    D_001F2440[1] = 0;
    D_001F2440[2] = 0;
    D_001F2440[3] = 0x6c918000u;
    D_001F2430[0] = 0;
    D_001F2430[1] = 0;
    D_001F2430[2] = 0;
    D_001F2430[3] = 0x17000000u;
}
