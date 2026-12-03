/* @orig func_001C40A0 0x001C40A0 */
#include "ps2types.h"
#include "engine/platform/memcard.h"

extern u32 memcard_validate_port_slot(s32 port, s32 slot);
extern u32 strlen(u64 path);
extern void strcpy(void *dst, u64 src);
extern void memcard_poll(void);

extern u8  D_00245434;
extern u8  D_00245435;
extern u8  D_00245438;
extern u32 D_0024543C;
extern u32 D_00245440;
extern u8  D_00245454[];
extern u32 D_00245C5C;
extern u32 D_00245C60;

/* Queues an asynchronous sceMcOpen on (port, slot, path, mode) storing the resulting fd in out_fd. */
u32 memcard_open(u32 port, u32 slot, u32 path, u32 mode, u32 out_fd)
{
    u32 status;

    status = memcard_validate_port_slot((s32)port, (s32)slot) & 0xFF;
    if (status == 0) {
        if (strlen(path) >= MC_MAX_PATH_LEN) {
            status = MC_ERR_PATH_TOO_LONG;
        }
    }

    if ((status & 0xFF) == 0) {
        D_00245434 = MC_STATUS_QUEUED;
        D_00245438 = MC_CMD_OPEN;
        D_0024543C = port;
        D_00245440 = slot;
        strcpy(D_00245454, path);
        D_00245C5C = mode;
        D_00245C60 = out_fd;
        memcard_poll();
    } else {
        D_00245434 = MC_STATUS_ERROR;
        D_00245435 = (u8)status;
    }

    return status;
}
