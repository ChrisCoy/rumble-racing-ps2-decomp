/* @orig func_00109AD0 0x00109AD0 */
#include "ps2types.h"

extern void _Exit(s32 status);

/* Stub for POSIX kill: exits with sig when pid == 1, otherwise returns 0. */
s32 kill(s32 pid, s32 sig) {
    if (pid == 1) {
        _Exit(sig);
    }
    return 0;
}
