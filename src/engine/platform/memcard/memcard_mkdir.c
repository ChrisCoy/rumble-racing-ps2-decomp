/* @orig func_001C4520 0x001C4520 */
#include "ps2types.h"
#include "engine/platform/memcard.h"

extern u8  D_00245434;
extern u8  D_00245435;
extern u8  D_00245438;
extern u32 D_0024543C;
extern u32 D_00245440;
extern u8  D_00245454[];

extern u32 memcard_validate_port_slot(s32 port, s32 slot);
extern u32 strlen(u64 path);
extern void strcpy(void *dst, u64 src);
extern void memcard_poll(void);

/* Queues an asynchronous sceMcMkdir operation for (port, slot, path). */
u32 memcard_mkdir(u32 port, u32 slot, u32 path) {
    u32 status;

    status = memcard_validate_port_slot((s32)port, (s32)slot);
    if ((u8)status == 0) {
        if (strlen(path) >= MC_MAX_PATH_LEN) {
            status = MC_ERR_PATH_TOO_LONG;
        }
    }

    if ((u8)status == 0) {
        D_00245434 = MC_STATUS_QUEUED;
        D_00245438 = MC_CMD_MKDIR;
        D_0024543C = port;
        D_00245440 = slot;
        strcpy(D_00245454, path);
        memcard_poll();
    } else {
        D_00245434 = MC_STATUS_ERROR;
        D_00245435 = (u8)status;
    }

    return status;
}
