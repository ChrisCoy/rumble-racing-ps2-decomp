#include "ps2types.h"

struct FxSparkNode {
    struct FxSparkNode *next;
};

extern void fx_particle_update_system(f32 dt, struct FxSparkNode *node);
extern void fx_spark_sweep_dead(void); /* func_00173B80 */
extern struct FxSparkNode *D_001F273C; /* gp+0x104C */

/*
 * fx_spark_update_all (@orig func_00173C10)
 *
 * Updates every active spark FX node by dt, then sweeps dead nodes.
 */
void fx_spark_update_all(f32 dt)
{
    struct FxSparkNode *curr = D_001F273C;
    while (curr != NULL) {
        fx_particle_update_system(dt, curr);
        curr = curr->next;
    }
    fx_spark_sweep_dead();
}
