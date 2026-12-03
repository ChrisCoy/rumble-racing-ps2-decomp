#include "ps2types.h"

struct FxSparkNode {
    struct FxSparkNode *next;
};

extern struct FxSparkNode *D_0000104C;
extern struct FxSparkNode *fx_spark_emitter_create(void *cfg);

/*
 * fx_spark_spawn (@orig func_00173B40)
 *
 * Allocates a spark FX node via func_00173090(cfg) and prepends it to the
 * active list rooted at D_0000104C (gp+0x104C).
 */
struct FxSparkNode *fx_spark_spawn(void *cfg)
{
    struct FxSparkNode *node = fx_spark_emitter_create(cfg);
    if (node == NULL) {
        return NULL;
    }

    if (D_0000104C != NULL) {
        node->next = D_0000104C;
    }
    D_0000104C = node;

    return node;
}
