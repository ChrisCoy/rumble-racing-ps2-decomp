#include "ps2types.h"

extern s32 D_001F1AA4;
extern u32 *D_001F1B80;
extern void gs_payload_commit(s32 qwc); /* func_0012C770 */

#define VIF_CMD_FLUSHA 0x13000000
#define VIF_CMD_DIRECT 0x50000000

/*
 * gs_quad_batch_end (@orig func_00156210)
 *
 * Finalizes the active quad batch: if any packets were written past the
 * 1-qword header, patches the header with VIF1 FLUSHA + DIRECT(qwc-1) and
 * commits the qword count to the GS ordering table.
 */
void gs_quad_batch_end(void)
{
    if (D_001F1AA4 < 5) {
        gs_payload_commit(0);
    } else {
        u32 *hdr = D_001F1B80;
        s32 qwc = D_001F1AA4 / 4;
        hdr[0] = 0;
        hdr[1] = 0;
        hdr[2] = VIF_CMD_FLUSHA;
        hdr[3] = (u32)(qwc - 1) | VIF_CMD_DIRECT;
        gs_payload_commit(D_001F1AA4 / 4);
    }
}
