/* @orig func_001B6240 0x001B6240 */
#include "ps2types.h"

extern void heap_sys_free(void *ptr);
extern void iop_sif_remove_cmd_handler(s32 id);

extern void *D_001F4020; /* raw EE transfer buffer */
extern void *D_001F401C; /* SIF handler registered flag */
extern u32 D_001F4024;   /* audio IOP bridge ready flag */

/* Shuts down the EE<->IOP audio SIF bridge, freeing the EE buffer and removing handler 0. */
void audio_iop_shutdown(void)
{
    if (D_001F4020 != NULL) {
        heap_sys_free(D_001F4020);
        D_001F4020 = NULL;
    }
    if (D_001F401C != NULL) {
        iop_sif_remove_cmd_handler(0);
        D_001F401C = NULL;
    }
    D_001F4024 = 0;
}
