#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void sceSifExitCmd(void);

/* Shuts down the SIF command subsystem (tail-calls sceSifExitCmd). */
void iop_sif_exit(void)
{
    sceSifExitCmd();
}
