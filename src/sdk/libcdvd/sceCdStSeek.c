/* @orig func_00112208 0x00112208 */
#include "ps2types.h"

extern u8 D_001DC040[];
/* sceCdStream(lsn, nsectors, buf, cmd, mode) */
extern s32 sceCdStream(u32 lsn, u32 nsectors, void *buf, s32 cmd, void *mode); /* func_001124D0 */

/* sceCdStSeek: stream command 4 (seek) at lsn with the default read mode.
 * NOTE: the original passes the 5th argument in $t0 (Metrowerks EABI). */
s32 sceCdStSeek(u32 lsn)
{
    return sceCdStream(lsn, 0, NULL, 4, D_001DC040);
}
