#include "ps2types.h"

extern u8 D_001EA780[]; /* 13-entry physics prop preset table, stride 0x48 */

#define PHYS_PROP_PRESET_COUNT 13
#define PHYS_PROP_PRESET_SIZE  0x48

/*
 * phys_prop_get_preset_for_obj (@orig func_0014AF60)
 *
 * Looks up the 0x48-byte physics prop preset in D_001EA780 using the preset
 * index at obj+0xFC, returning NULL if outside [0, 12].
 */
u8 *phys_prop_get_preset_for_obj(void *obj)
{
    s32 index = *(s32 *)((u8 *)obj + 0xfc);
    if (index < 0 || index >= PHYS_PROP_PRESET_COUNT) {
        return 0;
    }
    return &D_001EA780[index * PHYS_PROP_PRESET_SIZE];
}
