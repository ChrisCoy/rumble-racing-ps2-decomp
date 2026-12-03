/* @orig func_001B9840 0x001B9840 */
#include "ps2types.h"

/*
 * Struct representing an entry in the global table at D_001F4A90.
 * Total size: 0x30 bytes (48 bytes).
 * In the original assembly, 128-bit MMI instructions (lq/sq) were disassembled
 * as andi.b / ext / ori.b, copying 0x10 bytes from source + 0x40 to entry + 0x00.
 */
struct Entry_001B9840 {
    u128 mmi_data;      /* 0x00 - 0x10: 128-bit vector/matrix data copied from param + 0x40 */
    u32 unk10;          /* 0x10 */
    u32 unk14;          /* 0x14 */
    f32 unk18;          /* 0x18 */
    f32 unk1c;          /* 0x1c */
    u32 unk20;          /* 0x20 */
    u8  unk24;          /* 0x24 */
    u8  unk25;          /* 0x25 */
    u8  unk26;          /* 0x26 */
    u8  pad27[9];       /* 0x27 - 0x30 */
};

struct GlobalContext_001B9840 {
    struct Entry_001B9840 entries[160]; /* 0x0000 - 0x1E00: 160 * 0x30 bytes */
    s32 count;                          /* 0x1E00 */
};

struct Param_001B9840 {
    u8 pad0[0x40];
    u128 mmi_data;      /* 0x40 */
    f32 unk50;          /* 0x50 */
    u32 unk54;          /* 0x54 */
    u32 unk58;          /* 0x58 */
};

extern struct GlobalContext_001B9840 *D_001F4A90;

/*
 * Appends up to two entries into the global entry list at D_001F4A90 (max 0xA0 = 160 entries).
 * If space is available, the first entry records values with unk18 = 0.0f and unk1c = unk50.
 * If space is still available, the second entry records values with unk18 = unk50 and
 * unk1c = unk50 + 0.015625f (0x3c800000). Both entries copy 16 bytes from param + 0x40.
 */
void fx_ring_emit_billboards(struct Param_001B9840 *src) {
    s32 count;
    struct Entry_001B9840 *entry;

    count = D_001F4A90->count;
    if (count < 0xA0) {
        D_001F4A90->count = count + 1;
        entry = &D_001F4A90->entries[count];

        entry->unk10 = src->unk54;
        entry->unk14 = src->unk58;
        ps2_copy_qword((u32)&entry->mmi_data, (u32)&src->mmi_data);   /* orig lq/sq (GCC: 2x ld/sd) */
        entry->unk18 = 0.0f;
        entry->unk1c = src->unk50;
        entry->unk20 = 0;
        entry->unk24 = 0;
        entry->unk26 = 0;
        entry->unk25 = 2;
    }

    count = D_001F4A90->count;
    if (count < 0xA0) {
        D_001F4A90->count = count + 1;
        entry = &D_001F4A90->entries[count];

        entry->unk10 = src->unk58;
        entry->unk14 = src->unk54;
        ps2_copy_qword((u32)&entry->mmi_data, (u32)&src->mmi_data);   /* orig lq/sq (GCC: 2x ld/sd) */
        entry->unk18 = src->unk50;
        entry->unk1c = src->unk50 + 0.015625f;
        entry->unk20 = 0;
        entry->unk24 = 0;
        entry->unk26 = 0;
        entry->unk25 = 2;
    }
}
