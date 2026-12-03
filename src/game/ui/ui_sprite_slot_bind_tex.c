/* @orig func_001A5C30 0x001A5C30 */
#include "ps2types.h"

/* Callee declarations */
extern s32 ui_sprite_slot_free(s32 arg0); /* func_0019FC60 */
extern s32 tex_bank_load(s32 arg0, s32 secondary); /* func_00128090 */
extern s32 tex_bank_get(s32 arg0); /* func_00164530 */

/* Global data / tables */
extern u8* D_0000120C;
extern u8  D_00001440[];

/*
 * Structure describing an entry in the table at 0x1440($gp).
 * Each entry is 0x24 (36) bytes:
 *   +0x00: u8 status / mode (set to 3)
 *   +0x04: s32 param5 (width / length / coord)
 *   +0x08: s32 param6
 *   +0x0C: s32 param7
 *   +0x10: s32 param8
 *   +0x14: f32 ratio1 (param7 / param5)
 *   +0x18: f32 ratio2 (param8 / param6)
 *   +0x1C: u32 packed_coord ((param1 >> 4 & 0x3ff) << 6) | ((param2 >> 4) & 0x3f)
 *   +0x20: s32 resource / handle
 */
struct Entry {
    u8  mode;           /* +0x00 */
    u8  pad01[3];
    s32 val1;           /* +0x04 */
    s32 val2;           /* +0x08 */
    s32 val3;           /* +0x0C */
    s32 val4;           /* +0x10 */
    f32 ratio1;         /* +0x14 */
    f32 ratio2;         /* +0x18 */
    u32 packed_val;     /* +0x1C */
    s32 handle;         /* +0x20 */
};

/**
 * Initializes and computes scale ratios and bitfield parameters for a given entry slot.
 * Returns 0: the original leaves $v0 = 0 (paddub v0,zero,zero at 0x1A5DBC), and the FrontEnd 00184A60 returns
 * whatever its last call to this function left in $v0 (found by `difftest.py tree 00184A60 --bisect`).
 */
s32 ui_sprite_slot_bind_tex(s32 param1, s32 param2, s32 param3, s32 slotIndex,
                   s32 param5, s32 param6, s32 param7, s32 param8)
{
    struct Entry *entry;
    s32 handle;
    u16 packed;

    ui_sprite_slot_free(slotIndex);

    if (param3 >= 2) {
        u8 *base = D_0000120C + param3 * 4;
        handle = *(s32 *)(base + 0x450);
        if (handle == 0) {
            handle = tex_bank_load(*(s32 *)(base + 0x44c), 0);   /* a1 = 0 in the jal delay slot */
            *(s32 *)(base + 0x450) = handle;
        }
    } else {
        handle = tex_bank_get(param3);
    }

    entry = (struct Entry *)&D_00001440[slotIndex * sizeof(struct Entry)];

    entry->handle = handle;
    entry->mode   = 3;
    entry->val1   = param5;
    entry->val2   = param6;
    entry->val3   = param7;
    entry->val4   = param8;
    entry->ratio1 = (f32)param7 / (f32)param5;
    entry->ratio2 = (f32)param8 / (f32)param6;

    packed = (u16)(((param1 >> 4) & 0x3FF) << 6);
    packed = (u16)((packed & 0xFFC0) | ((param2 >> 4) & 0x3F));
    entry->packed_val = (u32)packed;
    return 0;
}
