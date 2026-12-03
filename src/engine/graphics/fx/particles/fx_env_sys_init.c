#include "ps2types.h"

extern void fx_env_stub_init(void); /* func_001CF040 */
extern void fx_env_init_wave_tables(void);
extern void fx_env_setup_vif_buffers(void);

/* Environment FX manager (-0x3bc8($gp)): +0x32A0/+0x32A4 hold frame timers. */
extern u8 *D_001EDB28;

/*
 * fx_env_sys_init (@orig func_001CF070)
 *
 * Initializes the environment FX subsystems and zeroes both timer accumulators.
 */
void fx_env_sys_init(void)
{
    fx_env_stub_init();
    fx_env_init_wave_tables();
    fx_env_setup_vif_buffers();
    *(u32 *)(D_001EDB28 + 0x32A0) = 0;
    *(u32 *)(D_001EDB28 + 0x32A4) = 0;
}
