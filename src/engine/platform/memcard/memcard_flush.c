/* @orig func_001C43C0 0x001C43C0 */
#include "ps2types.h"
#include "engine/platform/memcard.h"

extern u32 memcard_check_ready(void);
extern void memcard_poll(void);

extern u8  D_00245434;
extern u8  D_00245435;
extern u8  D_00245438;
extern u32 D_00245444;

/* Queues an asynchronous sceMcFlush operation on file descriptor fd. */
u32 memcard_flush(u32 fd) {
    u32 res = memcard_check_ready();
    if ((u8)res != 0) {
        D_00245434 = MC_STATUS_ERROR;
        D_00245435 = (u8)res;
    } else {
        D_00245434 = MC_STATUS_QUEUED;
        D_00245438 = MC_CMD_FLUSH;
        D_00245444 = fd;
        memcard_poll();
    }
    return res;
}
