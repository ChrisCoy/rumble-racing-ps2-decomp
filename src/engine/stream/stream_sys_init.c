/* @orig func_001260B0 0x001260B0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void cdrom_set_callback(u32 value);
extern void *heap_alloc(u32 size, u32 align, u32 flag);
extern u32 freelist_pool_create(u32 param1, u32 param2, u32 param3);
extern s32 stream_slot_open(u32 param1, u32 param2);

/*
 * Global variables at specific gp-relative offsets
 * ($gp is ~0x001f16f0 based on disassembly offsets:
 *  -0x20a0($gp) -> 0x001EF650, etc.)
 */
extern s32 D_001EF650;
extern u32 D_001EF9B4;
extern u32 D_001EF648;
extern u32 D_001EF9D0;
extern u32 D_001EF9CC;
extern u8  D_001EF9B0;
extern u8  D_001EF9B1;
extern u8  D_001EF9B2;
extern u8  D_001EF9B3;
extern u8  D_001EF9D5;
extern u32 D_001EFBB8;
extern u8  D_001EFBB7;
extern u8  D_001EF9C4;
extern u8  D_001EF9BC;
extern u32 D_001EF9B8;
extern u8  D_001EF9D4;
extern u8  D_001EFBB5;
extern u8  D_001EFBB6;
extern u8  D_001EFBB4;
extern s32 D_001EF9C0;

extern u32 D_001EFCC0[];
extern u32 D_001EFBC0[];

extern u32 D_001EFB98;
extern void *D_001EFB90;
extern void *D_001EFBB0;
extern u32 D_001EFBAC;
extern u32 D_001EFBA8;
extern u32 D_001EFBA0;
extern u32 D_001EFB94;

extern u32 D_001EF890[];
extern u32 D_001EF994;
extern u32 D_001EF990;

extern u32 D_001EF780[];
extern u32 D_001EF884;
extern u32 D_001EF880;
extern u8  D_001EF774;
extern u32 D_001EF76C;

extern u32 D_001EF660[];
extern u32 D_001EF764;
extern u32 D_001EF760;
extern u8  D_001EF768;
extern u32 D_001EF9D8;

extern u8  D_001F21BE;

/**
 * func_001260B0 - Initializes subsystems, clears table entries, allocates buffers,
 *                 and attempts initialization via func_00125F30 up to 4 times.
 */
void stream_sys_init(u32 param_1, s32 param_2) {
    s32 i;
    u8 *buf;
    void *prev;

    D_001EF650 = param_2;
    D_001EF9B4 = 0;
    D_001EF648 = 0;
    D_001EF9D0 = 0;
    D_001EF9CC = 0;

    cdrom_set_callback(0x1237b0);

    D_001EF9B0 = 0;
    D_001EF9B1 = 0;
    D_001EF9B2 = 0;
    D_001EF9B3 = 0xff;

    D_001EF9D5 = 0;
    D_001EFBB8 = 0;
    D_001EFBB7 = 0;

    D_001EF9C4 = 0;
    D_001EF9BC = 0;
    D_001EF9B8 = 0;
    D_001EF9D4 = 0;
    D_001EFBB5 = 0;
    D_001EFBB6 = 0;
    D_001EFBB4 = 0;
    D_001EF9C0 = -1;

    for (i = 0; i < D_001EF650; i++) {
        D_001EFCC0[i] = 0;
        D_001EFBC0[i] = 0;
    }

    D_001EFB98 = 0;
    D_001EFB90 = heap_alloc(D_001EF650 * 0x6040, 2, 0x40);

    buf = (u8 *)D_001EFB90;
    prev = NULL;
    for (i = D_001EF650; i != 0; i--) {
        D_001EFBB0 = buf;
        *(void **)buf = prev;
        *(u32 *)(buf + 8) = 0;
        *(u32 *)(buf + 12) = 0;
        prev = buf;
        buf += 0x6040;
    }

    D_001EFBB0 = prev;
    D_001EFBAC = 0;
    D_001EFBA8 = 0;
    D_001EFBA0 = 0;
    D_001EFB98 = freelist_pool_create(0x200, 8, 1);
    D_001EFB94 = 0;

    for (i = 0; i < 0x40; i += 2) {
        D_001EF890[i] = 0;
        D_001EF890[i + 1] = 0;
    }

    D_001EF994 = 0;
    D_001EF990 = 0;

    for (i = 0; i < 0x40; i += 2) {
        D_001EF780[i] = 0;
        D_001EF780[i + 1] = 0;
    }

    D_001EF884 = 0;
    D_001EF880 = 0;
    D_001EF774 = 0;
    D_001EF76C = 0;

    for (i = 0; i < 0x40; i += 2) {
        D_001EF660[i] = 0;
        D_001EF660[i + 1] = 0;
    }

    D_001EF764 = 0;
    D_001EF760 = 0;
    D_001EF768 = 0;
    D_001EF9D8 = 0;

    for (i = 0; i < 4; i++) {
        if (stream_slot_open(param_1, D_001F21BE == 0) >= 0) {
            break;
        }
    }
}
