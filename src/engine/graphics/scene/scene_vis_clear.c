/* @orig func_0016F270 0x0016F270 */
#include "ps2types.h"

typedef struct SceneVisEntry {
    u8 _pad_00[4];
    u8 visible; /* 0x04: non-zero when sector is visible this frame */
    u8 _pad_05[3];
} SceneVisEntry;

typedef struct SceneVisTable {
    SceneVisEntry entries[257]; /* 0x000..0x807 */
    u8            _pad_808[4];
    volatile s32  count;        /* 0x80C: number of registered sector entries */
} SceneVisTable;

/* Clears the per-frame visibility flag on every registered sector entry. */
void scene_vis_clear(SceneVisTable *table)
{
    SceneVisEntry *entry = table->entries;
    for (s32 i = 0; i < table->count; i++) {
        entry->visible = 0;
        entry++;
    }
}
