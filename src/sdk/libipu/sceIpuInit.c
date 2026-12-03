/* @orig func_00108CD8 0x00108CD8 */
#include "ps2types.h"

static inline void ipu_wait_busy(void) {
    while ((s32)(*(volatile u32 *)0x10002010u) < 0) {
    }
}

/* Resets IPU and loads default quantization/VLC tables via IPU_IN FIFO. */
void sceIpuInit(void) {
    ps2_di();
    *(volatile u32 *)0x1000F590u = *(volatile u32 *)0x1000F520u | 0x00010000u;
    *(volatile u32 *)0x1000B400u = 1;
    *(volatile u32 *)0x1000F590u = *(volatile u32 *)0x1000F520u & 0xFFFEFFFFu;
    ps2_ei();

    *(volatile u32 *)0x10002010u = 0x40000000u;
    ipu_wait_busy();

    *(volatile u32 *)0x10002000u = 0;
    ipu_wait_busy();

    ps2_copy_qword(0x10007010u, 0x001DBEE0u);
    ps2_copy_qword(0x10007010u, 0x001DBEF0u);
    ps2_copy_qword(0x10007010u, 0x001DBF00u);
    ps2_copy_qword(0x10007010u, 0x001DBF10u);
    ps2_copy_qword(0x10007010u, 0x001DBF20u);
    ps2_copy_qword(0x10007010u, 0x001DBF20u);
    ps2_copy_qword(0x10007010u, 0x001DBF20u);
    ps2_copy_qword(0x10007010u, 0x001DBF20u);

    *(volatile u32 *)0x10002000u = 0x50000000u;
    ipu_wait_busy();

    *(volatile u32 *)0x10002000u = 0x58000000u;
    ipu_wait_busy();

    ps2_copy_qword(0x10007010u, 0x001DBF30u);
    ps2_copy_qword(0x10007010u, 0x001DBF40u);

    *(volatile u32 *)0x10002000u = 0x60000000u;
    ipu_wait_busy();

    *(volatile u32 *)0x10002000u = 0x90000000u;
    ipu_wait_busy();

    *(volatile u32 *)0x10002010u = 0x40000000u;
    ipu_wait_busy();

    *(volatile u32 *)0x10002000u = 0;
    ipu_wait_busy();
}
