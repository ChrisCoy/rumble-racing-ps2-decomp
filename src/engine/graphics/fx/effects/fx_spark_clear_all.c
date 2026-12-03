#include "ps2types.h"

struct FxSparkNode {
    struct FxSparkNode *next;
};

extern struct FxSparkNode *D_001F273C;
extern void fx_spark_emitter_destroy(struct FxSparkNode *node);

/*
 * fx_spark_clear_all (@orig func_00173CC0)
 *
 * Destroys all active spark FX nodes and clears the list head to NULL.
 */
void fx_spark_clear_all(void)
{
    struct FxSparkNode *curr = D_001F273C;
    while (curr != NULL) {
        struct FxSparkNode *next = curr->next;
        fx_spark_emitter_destroy(curr);
        curr = next;
    }
    D_001F273C = NULL;
}
