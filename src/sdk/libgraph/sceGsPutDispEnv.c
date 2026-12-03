/* @orig func_001004B8 0x001004B8 */
#include "ps2types.h"

/*
 * sceGsPutDispEnv:
 * Writes display environment registers to the GS privileged registers
 * based on the mode returned by func_001001D0().
 */

extern void *gs_get_graph_state(void);

typedef struct {
    u64 pmode;      /* 0x00 */
    u64 smode2;     /* 0x08 */
    u64 dispfb;     /* 0x10 */
    u64 display;    /* 0x18 */
    u64 extbuf;     /* 0x20 */
} sceGsDispEnv;

void sceGsPutDispEnv(const sceGsDispEnv *env) {
    s16 *res = (s16 *)gs_get_graph_state();

    if (res[3] == 1) {
        ps2_sd64(0x12000000, env->pmode);
        ps2_sd64(0x12000070, env->dispfb);
        ps2_sd64(0x12000080, env->display);
        ps2_sd64(0x120000C0, env->extbuf);
    } else {
        ps2_sd64(0x12000000, env->pmode);
        ps2_sd64(0x12000020, env->smode2);
        ps2_sd64(0x12000090, env->dispfb);
        ps2_sd64(0x120000A0, env->display);
        ps2_sd64(0x120000E0, env->extbuf);
    }
}
