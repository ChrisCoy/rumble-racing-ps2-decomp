/* @orig func_00123DC0 0x00123DC0 */
#include "ps2types.h"

/*
 * Struct representing an entry in the table starting at gp - 0x1d10.
 * Entry size is 0xd8 (216) bytes:
 *   a1 * 8 + a1 = a1 * 9
 *   (a1 * 9) * 4 - (a1 * 9) = a1 * 27
 *   (a1 * 27) * 8 = a1 * 216 (0xd8)
 */
struct RaceEntry {
    u8 pad_00[0x14];
    u16 unk_14;
    u16 unk_16;
    u16 unk_18;
    s16 unk_1a;
    u8 pad_1c[0xd8 - 0x1c];
};

/* Global variables relative to gp */
#define D_00123DC0_index ((s32)GP32(-0x1D14))
#define D_00123DC0_table ((struct RaceEntry *)(ps2_gp - 0x1D10))
#define D_00123DC0_flag  (GP8(0xACE))
#define D_00123DC0_limit (GP8(0xA80))

/*
 * func_00123DC0: Computes a progress / scaling value based on the current race entry.
 */
u32 stream_get_load_progress(void) {
    struct RaceEntry *entry = &D_00123DC0_table[D_00123DC0_index];
    u16 div_val = entry->unk_16;

    if (div_val == 0xffff || div_val == 0) {
        return entry->unk_18;
    }

    if (D_00123DC0_flag != 0) {
        return ((u32)entry->unk_14 << 10) / div_val;
    }

    if (entry->unk_1a == -2) {
        return 0x400;
    }

    if (entry->unk_1a == -1) {
        return (((u32)entry->unk_14 << 9) / div_val) + 0x200;
    }

    if (entry->unk_1a == 0) {
        return ((u32)entry->unk_14 << 8) / div_val;
    }

    {
        s16 val = entry->unk_1a;
        if (D_00123DC0_limit < val) {
            val = D_00123DC0_limit;
        }
        return (u32)((((s32)val << 8) / (s32)D_00123DC0_limit) + 0x100);
    }
}
