/* @orig func_00123090 0x00123090 */
#include "ps2types.h"
#include "engine/platform/pad.h"

extern s32 D_001EF388;     /* pad tick counter (+= 5 per poll) */
extern s32 D_001EF640;     /* pad poll frame counter (+= 1 per poll) */
extern u8 D_001EF390[];    /* PadState[2] */
extern u8 D_001EF600[];    /* PadReadBuf[2] */
extern void pad_poll_port(s32 port, s32 slot, void *read_buf, void *pad_state); /* func_00122A00 */

/**
 * pad_poll_all - advance pad tick/frame counters and poll both controller ports (0 and 1).
 *
 * 7 callers.
 * @orig func_00123090
 */
void pad_poll_all(void) {
    s32 port;
    u8 *state;
    u8 *buf;

    D_001EF388 += 5;
    D_001EF640 += 1;

    state = D_001EF390;
    buf = D_001EF600;
    for (port = 0; port < PAD_PORT_COUNT; port++) {
        pad_poll_port(port, 0, buf, state);
        state += sizeof(PadState);
        buf += sizeof(PadReadBuf);
    }
}
