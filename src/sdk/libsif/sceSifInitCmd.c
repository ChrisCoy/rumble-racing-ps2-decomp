/* @orig func_0010B678 0x0010B678 */
#include "ps2types.h"

extern void FlushCache(s32 a0);
extern void sceSifSetDChain(void);
extern s32 AddDmacHandler(s32 a0, void *a1, s32 a2);
extern void EnableDmac(s32 a0);
extern u32 sceSifGetReg(u32 a0);
extern void sceSifSetReg(u32 a0, u32 a1);
extern s32 sceSifSendCmd(u32 a0, void *a1, s32 a2, s32 a3, s32 t0, s32 t1);
extern void func_0010B620(void);
extern void func_0010B600(void);
extern void _sceSifCmdIntrHdlr(void);

extern s32 D_001DBF74;
extern s32 D_001F7514;
extern u32 D_001F7440[];
extern u32 D_001F74C0[];
extern u32 D_001F7500[];
extern u32 D_001F7518[];
extern u32 D_001F7540[];
extern u32 D_001F7640[];

/* Returns v0 like the original: the busy flag on the early exit, else func_0010BB10's result (tail call). */
s32 sceSifInitCmd(void) {
    s32 i;
    u32 v0;
    s32 busy;

    do {
        ps2_di();
        ps2_sync_p();
    } while ((ps2_mfc0_status() & 0x10000u) != 0);

    busy = D_001DBF74;
    if (busy != 0) {
        ps2_ei();
        return busy;
    }

    D_001DBF74 = 1;
    D_001F7518[0] = (u32)D_001F7440 | 0x20000000u;
    D_001F7518[1] = (u32)D_001F74C0 | 0x20000000u;
    D_001F7518[2] = 0;
    D_001F7518[3] = (u32)D_001F7540;
    D_001F7518[4] = 32;
    D_001F7518[5] = 0;
    D_001F7518[6] = 0;
    D_001F7518[7] = (u32)D_001F7640;

    for (i = 0; i < 64; i++) {
        ((volatile u32 *)D_001F7540)[i] = 0;
    }
    for (i = 0; i < 32; i++) {
        ((volatile u32 *)D_001F7640)[i] = 0;
    }

    D_001F7540[0] = (u32)&func_0010B620;
    D_001F7540[1] = (u32)D_001F7518;
    D_001F7540[2] = (u32)&func_0010B600;
    D_001F7540[3] = (u32)D_001F7518;

    ps2_ei();
    FlushCache(0);

    if ((*(volatile u32 *)0x1000E010u & 0x20u) != 0) {
        *(volatile u32 *)0x1000E010u = 0x20u;
    }
    if ((*(volatile u32 *)0x1000C000u & 0x100u) == 0) {
        sceSifSetDChain();
    }

    D_001F7514 = AddDmacHandler(5, (void *)&_sceSifCmdIntrHdlr, 0);
    EnableDmac(5);

    v0 = sceSifGetReg(0x80000000u);
    D_001F7518[2] = v0;
    if (v0 != 0) {
        D_001F7500[4] = (u32)D_001F7440;
        return sceSifSendCmd(0x80000000u, D_001F7500, 20, 0, 0, 0);
    } else {
        while ((sceSifGetReg(4) & 0x20000u) == 0) {
        }
        v0 = sceSifGetReg(2);
        D_001F7518[2] = v0;
        sceSifSetReg(0x80000000u, v0);
        sceSifSetReg(0x80000001u, (u32)D_001F7518);
        D_001F7500[4] = (u32)D_001F7440;
        D_001F7500[3] = 0;
        return sceSifSendCmd(0x80000002u, D_001F7500, 20, 0, 0, 0);
    }
}
