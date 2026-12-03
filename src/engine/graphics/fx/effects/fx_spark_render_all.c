#include "ps2types.h"

extern void fx_spark_emitter_render(void *node);

/*
 * fx_spark_render_all (@orig func_00173C70)
 *
 * Renders every active spark FX node on the list at gp+0x104C.
 */
void fx_spark_render_all(void)
{
    u32 *node = (u32 *)GP32(0x104C);
    while (node != NULL) {
        fx_spark_emitter_render(node);
        node = (u32 *)(*node);
    }
}
