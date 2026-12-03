#include "ps2types.h"

extern s32 sceIpuSync(s32 mode); /* func_00108C70 */

#define REG_IPU_CMD (*(volatile u32 *)0x10002000)

/* Reads the next byte from the IPU bitstream via FDEC (0x40000000) and advances 8 bits. */
u32 ipu_read_byte(void)
{
    u32 val;

    REG_IPU_CMD = 0x40000000;
    sceIpuSync(0);
    val = REG_IPU_CMD >> 24;
    sceIpuSync(0);
    REG_IPU_CMD = 0x40000008;
    sceIpuSync(0);

    return val;
}
