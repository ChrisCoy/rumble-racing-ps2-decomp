/* @orig func_00108AA0 0x00108AA0 */
#include "ps2types.h"

/*
 * Structure matching the DMA context passed to sceIpuRestartDMA.
 * Offsets:
 *   0x00: to_size / qwc
 *   0x04: to_madr / chcr / opt
 *   0x08: to_madr
 *   0x0C: to_chcr
 *   0x10: from_madr (D3_MADR)
 *   0x14: from_qwc  (D3_QWC)
 *   0x18: from_chcr (D3_CHCR)
 *   0x1C: ipu_cmd
 */
struct IpuDmaEnv {
    u32 to_size;      /* 0x00 */
    u32 to_tadr;      /* 0x04 */
    u32 to_madr;      /* 0x08 */
    u32 to_chcr;      /* 0x0C */
    u32 from_madr;    /* 0x10 */
    u32 from_qwc;     /* 0x14 */
    u32 from_chcr;    /* 0x18 */
    u32 ipu_cmd;      /* 0x1C */
};

/*
 * func_00108AA0 (sceIpuRestartDMA)
 *
 * Restarts IPU DMA transfer channels (channel 3: IPU from memory / channel 4: IPU to memory)
 * and issues an IPU command, waiting on busy flags / DMA completion sync.
 */
void sceIpuRestartDMA(struct IpuDmaEnv *env) {
    u32 cmd = env->ipu_cmd;
    u32 to_madr = env->to_madr;
    u32 v1 = (cmd >> 8) & 0xF;
    u32 t4 = cmd & 0x7F;
    u32 v0 = (cmd >> 16) & 3;
    u32 to_size = env->to_size;
    u32 sum = v0 + v1;
    u32 from_madr = env->from_madr;
    u32 new_to_madr = to_madr + sum;
    u32 shift_sum = sum << 4;
    u32 new_to_size = to_size - shift_sum;
    u32 from_qwc;

    if (from_madr != 0) {
        from_qwc = env->from_qwc;
        if (from_qwc != 0) {
            *(volatile u32 *)0x1000B010 = from_madr;
            *(volatile u32 *)0x1000B020 = env->from_qwc;
            u32 chcr = env->from_chcr | 0x100;

            do {
                __asm__ volatile(".byte 0x39, 0x00, 0x00, 0x42\n\t.word 0x0000040f" ::: "memory");
            } while (__builtin_mips_mfc0(12, 0) & 0x10000);

            *(volatile u32 *)0x1000F590 = *(volatile u32 *)0x1000F520 | 0x10000;
            *(volatile u32 *)0x1000B000 = chcr;
            *(volatile u32 *)0x1000F590 = *(volatile u32 *)0x1000F520 & 0xFFFEFFFF;
            __asm__ volatile(".byte 0x38, 0x00, 0x00, 0x42" ::: "memory");
        }
    }

    while ((s32)*(volatile u32 *)0x10002010 < 0) {
        /* wait while IPU CTRL busy */
    }

    *(volatile u32 *)0x10002000 = t4;

    while ((s32)*(volatile u32 *)0x10002010 < 0) {
        /* wait while IPU CTRL busy */
    }

    if (new_to_size != 0 && new_to_madr != 0) {
        *(volatile u32 *)0x1000B410 = new_to_size;
        *(volatile u32 *)0x1000B430 = env->to_tadr;
        *(volatile u32 *)0x1000B420 = new_to_madr;
        u32 chcr2 = env->to_chcr | 0x100;

        do {
            __asm__ volatile(".byte 0x39, 0x00, 0x00, 0x42\n\t.word 0x0000040f" ::: "memory");
        } while (__builtin_mips_mfc0(12, 0) & 0x10000);

        *(volatile u32 *)0x1000F590 = *(volatile u32 *)0x1000F520 | 0x10000;
        *(volatile u32 *)0x1000B400 = chcr2;
        *(volatile u32 *)0x1000F590 = *(volatile u32 *)0x1000F520 & 0xFFFEFFFF;
        __asm__ volatile(".byte 0x38, 0x00, 0x00, 0x42" ::: "memory");
    }
}
