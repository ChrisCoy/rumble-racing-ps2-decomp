#include "ps2types.h"

extern void sceSifRemoveCmdHandler(s32 cid); /* func_0010B9B0 */

/* Removes a SIF command handler with EE interrupts disabled. */
void iop_sif_remove_cmd_handler(s32 cid)
{
    ps2_di();
    sceSifRemoveCmdHandler(cid);
    ps2_ei();
}
