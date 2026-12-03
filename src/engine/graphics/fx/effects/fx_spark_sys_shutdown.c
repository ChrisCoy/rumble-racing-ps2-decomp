/* @orig func_00173D20 0x00173D20 */
#include "ps2types.h"

extern void fx_spark_clear_all(void); /* func_00173CC0 */

/*
 * fx_spark_sys_shutdown (@orig func_00173D20)
 *
 * Tail-jump thunk to fx_spark_clear_all for fx_subsystems_shutdown.
 */
__attribute__((optimize("optimize-sibling-calls"))) void fx_spark_sys_shutdown(void)
{
    fx_spark_clear_all();
}
