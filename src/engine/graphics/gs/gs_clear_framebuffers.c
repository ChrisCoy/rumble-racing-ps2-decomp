#include "ps2types.h"

extern s32 sceGsSetDefDrawEnv(void *buf, s16 psm, s16 width, s16 height, s16 ztest, s16 zpsm);
extern s32 sceGsSetDefClear(void *buf, s16 ztest, s16 x, s16 y, s16 w, s16 h, u8 r, u8 g, u8 b, u8 a, u32 z);
extern void gs_wait_vsync(void); /* func_00122810 */
extern void FlushCache(s32 mode);

/*
 * Builds a 512x448 GS draw-env + black clear packet on the stack, waits for
 * VSync, and sends it directly over DMAC channel 2 (GIF).
 */
void gs_clear_framebuffers(void)
{
    struct {
        u64 gif_tag[2]; /* +0x00 */
        u8  draw_env[128]; /* +0x10 */
        u8  clear_env[96]; /* +0x90 */
    } pkt __attribute__((aligned(16)));

    s32 qwc1;
    s32 qwc_total;

    qwc1 = sceGsSetDefDrawEnv(pkt.draw_env, 0, 0x200, 0x1c0, 0, 0);
    qwc_total = qwc1 + sceGsSetDefClear(pkt.clear_env, 0, 0x700, 0x720, 0x200, 0x1c0, 0, 0, 0, 0, 0);

    /* GIFtag: NREG=1, EOP=1, NLOOP=qwc_total, REGS0=A+D (0xE) */
    pkt.gif_tag[0] = ((u64)(u32)qwc_total) | 0x1000000000008000ULL;
    pkt.gif_tag[1] = 0xe;

    gs_wait_vsync();
    FlushCache(0);

    /* DMAC Channel 2 (GIF): D2_QWC, D2_MADR, D_STAT, D2_CHCR (normal mode) */
    *(volatile u32 *)0x1000a020 = qwc_total + 1;
    *(volatile u32 *)0x1000a010 = (u32)(uintptr_t)&pkt;
    *(volatile u32 *)0x1000e010 = 4;
    *(volatile u32 *)0x1000a000 = 0x101;

    while ((*(volatile u32 *)0x1000e010 & 4) == 0) {
    }
}
