/* @orig func_0010E270 0x0010E270 */
#include "ps2types.h"

/*
 * func_0010E270 (sceSifResetIop)
 * Resets the IOP with an optional reboot command string and flags/arg.
 * Configures SIF DMA transfer buffer and registers to signal the IOP reboot sequence.
 */

/* External functions */
extern void sceSifStopDma(void);                 /* sceSifStopDma */
extern s32  sceSifGetReg(u32);                  /* sceSifGetReg */
extern void sceSifWriteBackDCache(void *, s32);          /* sceSifWriteBackDCache */
extern s32  sceSifSetDma(void *, s32);          /* sceSifSetDma */
extern void sceSifSetReg(u32, u32);             /* sceSifSetReg */

/* Global buffer at 0x001F9FC0 (0x00200000 - 0x6040) */
extern u8 D_001F9FC0[];

struct SifDmaTransfer {
    void *data;
    s32 reg;
    s32 size;
    s32 mode;
};

s32 sceSifResetIop(const char *arg, s32 mode) {
    struct SifDmaTransfer dma;
    u8 *buf = D_001F9FC0;
    s32 len = 0;
    s32 reg_val;

    sceSifStopDma();
    reg_val = sceSifGetReg(0x80000000);

    *(s32 *)(buf + 0x14) = mode;

    if (*arg != '\0') {
        do {
            buf[0x18 + len] = (u8)arg[len];
            len++;
        } while (arg[len] != '\0');
    }

    *(s32 *)(buf + 4) = 0;
    *(s32 *)(buf + 0x10) = len;
    *(s32 *)(buf + 8) = 0x80000003;
    *(u64 *)buf = (*(u64 *)buf & 0xffffffff00000000ULL) | 0x68ULL;

    dma.data = buf;
    dma.reg = reg_val;
    dma.size = 0x68;
    dma.mode = 0x44;

    sceSifWriteBackDCache(buf, 0x68);

    if (sceSifSetDma(&dma, 1) != 0) {
        sceSifSetReg(4, 0x10000);
        sceSifSetReg(4, 0x20000);
        sceSifSetReg(0x80000002, 0);
        sceSifSetReg(0x80000000, 0);
        return 1;
    }

    return 0;
}
