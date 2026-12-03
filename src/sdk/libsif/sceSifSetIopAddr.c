/* @orig func_0010E190 0x0010E190 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 _lf_bind(void);
extern s32 sceSifCallRpc(void *arg0, s32 arg1, s32 arg2, void *arg3, s32 arg4, void *arg5, s32 arg6, s32 arg7, s32 arg8);

/*
 * Global buffer / structure at 0x001F9D80
 * 0x00200000 - 0x6280 = 0x001F9D80
 */
struct SifSetIopData {
    u32 target_addr; /* 0x00: $s2 */
    u32 mode;        /* 0x04: $s0 (0: byte, 1: halfword, 2: word) */
    u32 value;       /* 0x08: copied from *data */
};

extern struct SifSetIopData D_001F9D80;
extern u8 D_001F9F80[];

/*
 * func_0010E190 (sceSifSetIopAddr)
 *
 * Sets memory on the IOP at target_addr to the value pointed to by src_ptr.
 * size_mode determines the transfer width:
 *   0 -> 1 byte (u8)
 *   1 -> 2 bytes (u16)
 *   2 -> 4 bytes (u32)
 */
s32 sceSifSetIopAddr(u32 target_addr, void *src_ptr, s32 size_mode)
{
    s32 res;

    res = _lf_bind();
    if (res < 0) {
        return (s32)0xFFFF0000;
    }

    D_001F9D80.target_addr = target_addr;
    D_001F9D80.mode = size_mode;

    if (size_mode == 0) {
        *(u8 *)&D_001F9D80.value = *(u8 *)src_ptr;
    } else if (size_mode == 1) {
        *(u16 *)&D_001F9D80.value = *(u16 *)src_ptr;
    } else if (size_mode == 2) {
        D_001F9D80.value = *(u32 *)src_ptr;
    } else {
        return (s32)0xFFFEFFFE;
    }

    res = sceSifCallRpc(D_001F9F80, 2, 0, &D_001F9D80, 0x20, &D_001F9D80, 0x10, 0, 0);
    if (res >= 0) {
        return 0;
    }

    return (s32)0xFFFEFFFF;
}
