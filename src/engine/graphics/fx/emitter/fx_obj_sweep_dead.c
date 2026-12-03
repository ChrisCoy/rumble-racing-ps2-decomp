#include "ps2types.h"

typedef struct FxObjNode {
    struct FxObjNode *next;   /* +0x00 */
    u32               unk_04; /* +0x04 */
    u32               unk_08; /* +0x08 */
    u32               flags;  /* +0x0C: bit 0x20000000 = dead */
} FxObjNode;

extern FxObjNode *D_001F0F14;
extern void fx_obj_destroy_particles(FxObjNode *node); /* func_001304B0 */

/* Unlinks and destroys every FX object in D_001F0F14 marked dead (flags & 0x20000000). */
void fx_obj_sweep_dead(void)
{
    FxObjNode *curr;
    FxObjNode *prev;
    FxObjNode *next;

    curr = D_001F0F14;
    prev = NULL;
    while (curr != NULL) {
        if ((curr->flags & 0x20000000) != 0) {
            next = curr->next;
            if (prev != NULL) {
                prev->next = next;
            } else {
                D_001F0F14 = next;
            }
            fx_obj_destroy_particles(curr);
            curr = next;
        } else {
            prev = curr;
            curr = curr->next;
        }
    }
}
