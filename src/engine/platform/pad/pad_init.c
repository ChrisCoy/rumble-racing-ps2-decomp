/* @orig func_00122860 0x00122860 */
#include "ps2types.h"

/*
 * Decoded R5900 instructions notes:
 * Prologue / Epilogue uses standard R5900 sd/ld or sq/lq for saving s0-s3, ra:
 * 0x7fbf0040 = sd $ra, 0x40($sp)
 * 0x7fb30030 = sd $s3, 0x30($sp)
 * 0x7fb20020 = sd $s2, 0x20($sp)
 * 0x7fb10010 = sd $s1, 0x10($sp)
 * 0x7fb00000 = sd $s0, 0x00($sp)
 * Epilogue:
 * 0x7bbf0040 = ld $ra, 0x40($sp)
 * 0x7bb30030 = ld $s3, 0x30($sp)
 * 0x7bb20020 = ld $s2, 0x20($sp)
 * 0x7bb10010 = ld $s1, 0x10($sp)
 * 0x7bb00000 = ld $s0, 0x00($sp)
 *
 * Special 0x70... instructions are R5900 MMI moves/transfers, e.g.:
 * 0x70002628 = mfhi1 / mflo1 / move
 * Specifically, $gp-relative addresses map to global variables.
 */

struct ChannelState {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    u32 unk4;
    u32 unk8;
    u8 unkC;
    u8 unkD;
    u8 padE[0x2a - 0xE];
    u8 unk2A;
    u8 pad2B;
};

#define g_pad_unkC (*(volatile u8 *)(ps2_gp - 0x2364))
#define g_pad_unkD (*(volatile u8 *)(ps2_gp - 0x2363))
#define g_pad_unkE (*(volatile u8 *)(ps2_gp - 0x2362))
#define g_channels ((struct ChannelState *)(ps2_gp - 0x2360))
#define g_pad_bufs ((u8 (*)[0x100])(ps2_gp - 0x22F0))
#define g_pad_flag (*(volatile u32 *)(ps2_gp - 0x20B0))

extern s32 scePadInit(s32 arg0);
extern s32 scePadPortOpen(s32, s32, void *);
extern void pad_shutdown(void);

/*
 * func_00122860:
 * Initializes communication/audio channels and states.
 * Returns 0 on success, -3 if init fails, or negative error code from channel setup.
 */
s32 pad_init(u8 param_1) {
    s32 i;
    s32 status;

    g_pad_unkE = param_1;
    g_pad_unkD = 0;

    if (scePadInit(0) != 1) {
        return -3;
    }

    g_pad_unkC = 1;

    for (i = 0; i < 2; i++) {
        g_channels[i].unk0 = 0;
        g_channels[i].unk4 = 1;
        g_channels[i].unkC = 0;
        g_channels[i].unkD = 0;
        g_channels[i].unk8 = 0;
        g_channels[i].unk2A = 0;
        g_channels[i].unk1 = 0;
        g_channels[i].unk2 = 0;
        g_channels[i].unk3 = 0;
    }

    status = -4;
    for (i = 0; i < 2; i++) {
        if (scePadPortOpen(i, 0, g_pad_bufs[i]) != 1) {
            pad_shutdown();
            return status;
        }
        g_channels[i].unk0 = 1;
        status--;
    }

    g_pad_flag = 0;
    return 0;
}
