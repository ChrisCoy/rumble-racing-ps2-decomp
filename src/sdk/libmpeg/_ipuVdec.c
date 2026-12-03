/* @orig func_001050A0 0x001050A0 */
#include "ps2types.h"

/* Unknown callee */
extern void _dispatchMpegCbNodata(u32);

/* Global variables and hardware registers */
extern u32 D_001DB5E4;
extern u32 D_001DB510[];
extern u32 D_001DB624;
extern s32 D_001DBE98;
extern s32 D_001DBE9C;
extern u32 D_001DB708;

#define IPU_CMD_REG  (*(volatile u32 *)0x10002000)
#define IPU_CTRL_REG (*volatile u32 *)0x10002010
#define IPU_BP_REG   (*volatile u32 *)0x10002020
#define IPU_TOP_REG  (*(volatile s64 *)0x10002030)

/**
 * _ipuVdec: Send VDEC / IPU command, wait for completion, and record IPU state.
 *
 * @param cmd Command parameter shifted into the IPU command field.
 * @return Low 16 bits of IPU_CMD result sign-extended.
 */
s16 _ipuVdec(s32 cmd) {
    s32 count;
    u32 cmdWord;
    s64 cmdResult;
    s64 top;
    u32 bp;

    count = 0;
    while ((*(volatile u32 *)0x10002010 & 0x80004000) == 0x80000000) {
        if (count >= 5001) {
            _dispatchMpegCbNodata(D_001DB5E4);
            count = 0;
        } else {
            count++;
        }
    }

    cmdWord = (cmd << 26) | 0x30000000;
    IPU_CMD_REG = cmdWord;
    D_001DB624 = D_001DB510[(s32)cmdWord >> 28];
    cmdResult = (s64)ps2_ld64(0x10002000);

    count = 0;
    while (cmdResult < 0) {
        if (count >= 5001) {
            count++;
            _dispatchMpegCbNodata(D_001DB5E4);
            count = 0;
        } else {
            count++;
        }
        cmdResult = (s64)ps2_ld64(0x10002000);
    }

    top = (s64)ps2_ld64(0x10002030);
    bp = (*(volatile u32 *)0x10002020);

    D_001DBE98 = (s32)top;
    if (top < 0) {
        D_001DBE9C = (s32)((-(bp & 0x1F)) & 0x1F);
    } else {
        D_001DBE9C = 32;
    }

    D_001DB708 = ((u32)cmdResult == 0);
    return (s16)(cmdResult & 0xFFFF);
}
