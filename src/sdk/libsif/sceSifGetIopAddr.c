/* @orig func_0010E0A0 0x0010E0A0 */
#include "ps2types.h"

/* Forward declarations */
extern s32 _lf_bind(void);
extern s32 sceSifCallRpc(void *p0, s32 p1, s32 p2, void *p3, s32 p4, void *p5, s32 p6, s32 p7, s32);

struct SifIopAddrReq {
    u32 addr;
    u32 size_mode;
};

extern struct SifIopAddrReq D_001F9D80;
extern u8 D_001F9F80[];

/*
 * sceSifGetIopAddr (func_0010E0A0)
 * Reads an 8-bit, 16-bit, or 32-bit value from IOP memory via SIF.
 * param_1 (a0): IOP address to read
 * param_2 (a1): Pointer to output buffer in EE memory
 * size_mode (a2): 0 = 1 byte (u8), 1 = 2 bytes (u16), 2 = 4 bytes (u32)
 */
s32 sceSifGetIopAddr(u32 iop_addr, void *dst, u32 size_mode) {
    if (_lf_bind() < 0) {
        return (s32)0xFFFF0000;
    }

    if (size_mode < 3) {
        D_001F9D80.addr = iop_addr;
        D_001F9D80.size_mode = size_mode;

        if (sceSifCallRpc(D_001F9F80, 3, 0, &D_001F9D80, 0x20, &D_001F9D80, 0x20, 0, 0) < 0) {
            return (s32)0xFFFEFFFF;
        }

        switch (size_mode) {
            case 0:
                *(u8 *)dst = *(u8 *)&D_001F9D80.addr;
                break;
            case 1:
                *(u16 *)dst = *(u16 *)&D_001F9D80.addr;
                break;
            case 2:
                *(u32 *)dst = *(u32 *)&D_001F9D80.addr;
                break;
            default:
                return (s32)0xFFFEFFFE;
        }

        return 0;
    }

    return (s32)0xFFFEFFFE;
}
