/* @orig func_001A7770 0x001A7770 */
#include "ps2types.h"

/* Forward declarations */
s32 iop_reboot_and_load_modules(void);
extern s32 sceSifSyncIop(void); /* func_0010E3C8 */
extern void sceSifSetCmdBuffer(void *addr, s32 size); /* func_0010B950 */
extern void sceSifInitRpc(void); /* func_0010BD60 */
extern void sceFsReset(void); /* func_0010CEF8 */
extern s32 sceSifRebootIop(void *addr); /* func_0010E410 */
extern void sceCdInit(s32 mode); /* func_001112D0 */
extern void sceCdMmode(s32 arg); /* func_00111C10 */
extern s32 iop_load_module(void *addr); /* func_001A78D0 */

/* Addresses referenced by lui 0x1f + addiu -0x72xx */
extern u8 D_001E8D50[];
extern u8 D_001E8D70[];
extern u8 D_001E8D80[];
extern u8 D_001E8D90[];
extern u8 D_001E8DA0[];
extern u8 D_001E8DB0[];
extern u8 D_001F30E0[];

/**
 * Initializes/synchronizes hardware subsystems, polls readiness,
 * performs self-checks on data blocks, and updates interrupt/DMA state.
 */
s32 iop_reboot_and_load_modules(void) {
    sceSifInitRpc();
    sceCdInit(0);
    sceCdMmode(1);

    while (sceSifRebootIop(D_001E8D50) == 0) {
        /* poll until ready */
    }

    while (sceSifSyncIop() == 0) {
        /* wait for completion */
    }

    sceSifInitRpc();
    sceCdInit(0);
    sceCdMmode(1);
    sceFsReset();

    if (iop_load_module(D_001E8D70) < 0) {
        return -1;
    }
    if (iop_load_module(D_001E8D80) < 0) {
        return -2;
    }
    if (iop_load_module(D_001E8D90) < 0) {
        return -3;
    }
    if (iop_load_module(D_001E8DA0) < 0) {
        return -4;
    }
    if (iop_load_module(D_001E8DB0) < 0) {
        return -5;
    }

    /* Disable interrupts and sync with COP0 Status */
    do {
        __asm__ volatile(".word 0x42000039");
        __asm__ volatile(".word 0x0000040f");
    } while (__builtin_mips_mfc0(12, 0) & 0x10000);

    sceSifSetCmdBuffer(D_001F30E0, 0x10);

    __asm__ volatile(".word 0x42000038");

    return 0;
}
