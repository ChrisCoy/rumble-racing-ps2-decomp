#include "ps2types.h"

#define PHYS_PROP_PRESET_COUNT 13

struct PhysPropPreset {
    u8 data[0x48];
};

extern struct PhysPropPreset D_FFFF9090[]; /* gp-relative D_001EA780 */

/*
 * phys_prop_get_preset (@orig func_0014AFA0)
 *
 * Returns a pointer to physics prop preset `index` (0..12), or NULL if out of range.
 */
void *phys_prop_get_preset(s32 index)
{
    if (index < 0 || index >= PHYS_PROP_PRESET_COUNT) {
        return 0;
    }
    return &D_FFFF9090[index];
}
