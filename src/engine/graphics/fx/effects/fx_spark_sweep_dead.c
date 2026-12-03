#include "ps2types.h"

#define FX_SPARK_FLAG_DEAD 0x10000000

struct FxSparkNode {
    struct FxSparkNode *next;  /* 0x00 */
    u8 pad_04[0x64];           /* 0x04 */
    u32 flags;                 /* 0x68 */
};

extern struct FxSparkNode *D_001F273C;
extern void fx_spark_emitter_destroy(struct FxSparkNode *node);

/*
 * fx_spark_sweep_dead (@orig func_00173B80)
 *
 * Walks the active spark FX list at D_001F273C (gp+0x104C), unlinking and
 * destroying any node whose flags (+0x68) has bit 0x10000000 set.
 */
void fx_spark_sweep_dead(void)
{
    struct FxSparkNode *curr;
    struct FxSparkNode *prev;
    struct FxSparkNode *next;

    curr = D_001F273C;
    if (curr == NULL) {
        return;
    }

    prev = NULL;
    do {
        next = curr->next;
        if (curr->flags & FX_SPARK_FLAG_DEAD) {
            if (prev != NULL) {
                prev->next = next;
            } else {
                D_001F273C = next;
            }
            fx_spark_emitter_destroy(curr);
        } else {
            prev = curr;
        }
        curr = next;
    } while (curr != NULL);
}
