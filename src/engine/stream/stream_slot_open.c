/* @orig func_00125F30 0x00125F30 */
#include "ps2types.h"

/*
 * Struct representing an entry of size 0xD8 (216 bytes).
 * Calculation from disassembly:
 * s1 * 8; (s1 * 8 + s1) = s1 * 9; s1 * 9 * 4 = s1 * 36;
 * (36 - 9) = 27; 27 * 8 = 216 (0xD8).
 */
typedef struct Entry0xD8 {
    s32 field_0;           /* 0x00 */
    s32 field_4;           /* 0x04 */
    s32 field_8;           /* 0x08 */
    s32 field_c;           /* 0x0C */
    u8  field_10;          /* 0x10 */
    u8  field_11;          /* 0x11 */
    s16 field_12;          /* 0x12 */
    s16 field_14;          /* 0x14 */
    u16 field_16;          /* 0x16 */
    s16 field_18;          /* 0x18 */
    s16 field_1a;          /* 0x1A */
    s32 field_1c;          /* 0x1C */
    s32 field_20;          /* 0x20 */
    s32 field_24;          /* 0x24 */
    s32 field_28;          /* 0x28 */
    s32 field_2c;          /* 0x2C */
    s16 field_30;          /* 0x30 */
    s16 field_32;          /* 0x32 */
    u8  pad_34[0x94 - 0x34];
    u8  sub_94[0xd4 - 0x94]; /* 0x94 */
    u8  field_d4;          /* 0xD4 */
    u8  pad_d5[3];
} Entry0xD8;

/* GP-relative globals */
extern s8 D_001EFBB5;            /* -0x1b3b($gp) */
extern s32 D_001EFCC0[];         /* -0x1a30($gp) */
extern s8 D_001EF9D5;            /* -0x1d1b($gp) */
extern s32 D_001EFBAC;           /* -0x1b44($gp) */
extern s32 D_001EFBA8;           /* -0x1b48($gp) */
extern s32 D_001EF9D8;           /* -0x1d18($gp) */
extern s32 D_001EF9DC;           /* -0x1d14($gp) */
extern Entry0xD8 D_001EF9E0[];   /* -0x1d10($gp) */

extern void strcpy(void *, u32);
extern s32 cdrom_open(u32);
extern s32 cdrom_file_size(s32);

/*
 * func_00125F30:
 * Initializes an entry in the table D_001EF9E0 if slot count < 2 and
 * conditions on various state flags are satisfied.
 */
s32 stream_slot_open(u32 param_1, s32 param_2) {
    s32 slot;
    Entry0xD8 *entry;
    s32 res;

    /* 00125F48: lb $v1, -0x1b3b($gp) — signed s8 index */
    if (D_001EFCC0[D_001EFBB5] != 0) {
        return -0x69;
    }

    if (D_001EF9D5 != 0) {
        return -0x68;
    }

    if (D_001EFBAC != 0) {
        return -0x67;
    }

    if (D_001EFBA8 != 0) {
        return -0x66;
    }

    slot = D_001EF9D8;
    if (slot > 1) {
        return -0x65;
    }
    if (slot <= 0) {
        slot = 0;
    }

    entry = &D_001EF9E0[slot];

    entry->field_12 = -1;
    entry->field_2c = 0;
    entry->field_8 = 0;
    entry->field_10 = 0;
    entry->field_11 = 1;
    entry->field_14 = 0;
    entry->field_16 = 0xffff;
    entry->field_18 = 0;
    entry->field_1a = 0;
    entry->field_1c = 0;
    entry->field_20 = 0;
    entry->field_24 = 0;
    entry->field_28 = 0;
    entry->field_c = -2;
    entry->field_30 = 0;
    entry->field_32 = 0;

    strcpy(entry->sub_94, param_1);
    entry->field_d4 = 0;

    if (param_2 != 0) {
        param_1 = 0x1E7AE0;
    }

    res = cdrom_open(param_1);
    entry->field_0 = res;

    if (entry->field_0 >= 0) {
        entry->field_4 = cdrom_file_size(entry->field_0);
        D_001EF9DC = slot;
        D_001EF9D8 = D_001EF9D8 + 1;
        return slot;
    }

    return res;
}
