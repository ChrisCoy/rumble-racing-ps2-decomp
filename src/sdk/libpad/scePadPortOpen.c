/* @orig func_0010E8A0 0x0010E8A0 */
#include "ps2types.h"

// Forward declarations of callees
extern s32 sceSifCallRpc(u32 a0, s32 a1, s32 a2, void *a3, s32 t0, void *t1, s32 t2, s32 t3, s32);
extern void memset(u8 *ptr, u32 val, u32 size);
extern void printf(u32 str, ...);

// External data
extern s32 D_001DBFA4;
extern u32 D_001E6628;
extern u32 D_001E6658;
extern u8 D_001FA040[];
extern u8 D_001FA090[];
extern u8 D_001FA180[];

struct PadRpcData {
    s32 state;      // 0x00
    s32 port;       // 0x04
    s32 slot;       // 0x08
    s32 res8C;      // 0x0C (return value)
    u32 padData;    // 0x10
    s32 res94;      // 0x14
};

extern struct PadRpcData D_001FA380;

struct PadSlotInfo {
    u32 padData;    // 0x00
    void *buf;      // 0x04
    s32 unk8;       // 0x08
    s32 unkC;       // 0x0C
    s32 open;       // 0x10
    s32 unk14;      // 0x14
    s32 unk18;      // 0x18
};

/*
 * scePadPortOpen (func_0010E8A0)
 * Opens a controller port/slot and initializes associated data buffers via RPC.
 */
s32 scePadPortOpen(s32 port, s32 slot, u8 *padData) {
    s32 i;
    u8 *p;
    struct PadSlotInfo *slotInfo;
    u32 *slotBuf;

    if (((u32)padData & 0x3f) != 0) {
        if (D_001DBFA4 != 0) {
            printf((u32)&D_001E6628, padData);
        }
        return 0;
    }

    slotInfo = (struct PadSlotInfo *)(D_001FA090 + port * 0x70 + slot * 0x1c);

    if (slotInfo->open == 1) {
        if (D_001DBFA4 != 0) {
            printf((u32)&D_001E6658, port, slot);
        }
        return 0;
    }

    p = padData;
    for (i = 1; i >= 0; i--) {
        *(u32 *)(p + 0x58) = 0;
        *(u8 *)(p + 0x70) = 5;
        *(u8 *)(p + 0x71) = 2;
        *(u8 *)(p + 0x67) = 0;
        memset(p, 0xff, 0x20);
        *(u32 *)(p + 0x60) = 0;
        p += 0x80;
    }

    D_001FA380.state = 1;
    D_001FA380.port = port;
    D_001FA380.slot = slot;
    D_001FA380.padData = (u32)padData;

    if (sceSifCallRpc((u32)D_001FA040, 1, 0, &D_001FA380, 0x80, &D_001FA380, 0x80, 0, 0) >= 0) {
        slotBuf = (u32 *)(D_001FA180 + (port << 8) + (slot << 6));

        slotInfo->open = 1;
        *slotBuf = 0;
        slotInfo->unkC = 0;
        slotInfo->unk8 = D_001FA380.res94;
        slotInfo->padData = (u32)padData;
        slotInfo->buf = slotBuf;

        return D_001FA380.res8C;
    }

    return 0;
}
