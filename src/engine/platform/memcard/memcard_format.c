/* @orig func_001C4000 0x001C4000 */
#include "ps2types.h"
#include "engine/platform/memcard.h"

extern u32 memcard_validate_port_slot(s32 port, s32 slot);
extern void memcard_poll(void);

extern u8  D_00245434; /* status */
extern u8  D_00245435; /* error code */
extern u8  D_00245438; /* pending opcode */
extern u32 D_0024543C; /* port */
extern u32 D_00245440; /* slot */

/* Queues an asynchronous sceMcFormat operation on (port, slot) and polls the state machine. */
u32 memcard_format(u32 port, u32 slot)
{
    u32 res = memcard_validate_port_slot((s32)port, (s32)slot);
    if ((u8)res == 0) {
        D_00245434 = MC_STATUS_QUEUED;
        D_00245438 = MC_CMD_FORMAT;
        D_0024543C = port;
        D_00245440 = slot;
        memcard_poll();
    } else {
        D_00245434 = MC_STATUS_ERROR;
        D_00245435 = (u8)res;
    }
    return res;
}
