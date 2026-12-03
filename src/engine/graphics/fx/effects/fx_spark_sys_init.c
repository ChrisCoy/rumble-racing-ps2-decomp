#include "ps2types.h"

/*
 * fx_spark_sys_init (@orig func_00173D10)
 *
 * Initializes the spark FX list head at gp+0x104C (D_001F273C) to NULL.
 */
void fx_spark_sys_init(void)
{
    GP32(0x104c) = 0;
}
