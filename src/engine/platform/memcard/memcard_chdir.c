/* @orig func_001C4600 0x001C4600 */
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
extern u32 D_00245C78;

/* Queues an asynchronous sceMcChdir operation for (port, slot, new_dir, out_cur_dir). */
u32 memcard_chdir(u32 port, u32 slot, u32 new_dir, u32 out_cur_dir) {
    u32 status;

    status = (u8)memcard_validate_port_slot(port, slot);
    if ((u8)status == 0) {
        if (strlen(new_dir) >= MC_MAX_PATH_LEN) {
            status = MC_ERR_PATH_TOO_LONG;
        }
    }

    if ((u8)status == 0) {
        D_00245434 = MC_STATUS_QUEUED;
        D_00245438 = MC_CMD_CHDIR;
        D_0024543C = port;
        D_00245454;
        strcpy(&D_00245454[0], new_dir);
        D_00245440 = slot;
        D_00245C78 = out_cur_dir;
        memcard_poll();
    } else {
        D_00245434 = MC_STATUS_ERROR;
        D_00245435 = (u8)status;
    }

    return status;
}
