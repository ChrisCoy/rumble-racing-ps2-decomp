#include "ps2types.h"

typedef struct FxEmitterNode {
    struct FxEmitterNode *next;       /* +0x00 */
    u8                    pad[0x24];
    u32                   flags;      /* +0x28: bit 2 = paused, bits 3..5 = trigger group */
} FxEmitterNode;

extern FxEmitterNode *D_001F0F10;

/* Enables (clears bit 2) all FX emitters in D_001F0F10 belonging to trigger group `group` (0..2). */
void fx_emitter_enable_by_group(s32 group)
{
    FxEmitterNode *curr;
    u32 mask;

    if (group < 0 || group >= 3) {
        return;
    }

    curr = D_001F0F10;
    if (curr == NULL) {
        return;
    }

    mask = 8 << group;
    do {
        if (curr->flags & mask) {
            curr->flags &= ~4;
        }
        curr = curr->next;
    } while (curr != NULL);
}
