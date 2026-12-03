/* @orig func_0012EB50 0x0012EB50 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void fx_tex_init_gs_packets(void);
extern s32 tex_bank_find_by_id(void *param_1, u16 param_2);

/*
 * External global variables
 */
extern u8 D_001F21BE;       /* cGp00000ace at 0xace($gp) */
extern u128 D_001E9BB0[];   /* Array of 64-byte (0x40) structures at -0x7b40($gp) */
extern s32 D_001EA2F0;      /* Loop count at -0x7400($gp) */

struct ItemContext {
    u32 unk00;
    u32 unk04;
    u8  unk08;
    u8  unk09;
    u8  pad0A[6];
    u64 data10;
    u64 data18;
    u64 data20;
    u64 data28;
    void *ptr30;
    u8  pad34[12];
};

struct ParamStruct {
    u8 pad[12];
    u8 *baseArray;  /* +0x0c */
    u8 *subArray;   /* +0x10 */
};

/*
 * func_0012EB50:
 * Iterates through an array of items, packing fields into 64-bit values
 * and clearing them if inactive.
 */
void fx_tex_table_bind_bank(struct ParamStruct *param)
{
    struct ItemContext *item;
    s32 i;

    fx_tex_init_gs_packets();

    item = (struct ItemContext *)D_001E9BB0;

    for (i = 0; i < D_001EA2F0; i++) {
        if (D_001F21BE == 0 || item->unk09 != 0) {
            u16 packed_coords;
            s32 idx;
            u8 *entry;
            u8 *subEntry;
            u64 val;

            packed_coords = (((item->unk00 >> 4) & 0x3ff) << 6) | ((item->unk04 >> 4) & 0x3f);

            idx = tex_bank_find_by_id(param, packed_coords);
            entry = param->baseArray + idx * 72; /* 0x48 = 72 */
            item->ptr30 = entry;

            subEntry = param->subArray + (*(s8 *)(entry + 0x44)) * 12;

            /* 0012EC0C..0012EC84: every lh/lb field is sign-extended to 64 bits before dsll/or */
            val = (u64)(s64)*(s16 *)(entry + 0x08)
                | ((u64)(s64)*(s16 *)(entry + 0x0a) << 14)
                | ((u64)(s64)*(s8 *)(entry + 0x30) << 20)
                | ((u64)(s64)*(s8 *)(entry + 0x42) << 26)
                | ((u64)(s64)*(s8 *)(entry + 0x43) << 30)
                | ((u64)(s64)(s8)item->unk08 << 34)
                | ((u64)(s64)*(s16 *)(subEntry + 0x06) << 37)
                | ((u64)(s64)*(s16 *)(subEntry + 0x0a) << 51)
                | (1ULL << 61);

            item->data10 = val;
            item->data18 = 6;
            item->data20 = 0x20;
            item->data28 = 0x14;
        } else {
            item->ptr30 = 0;
            item->data10 = 0;
            item->data18 = 0;
            item->data20 = 0;
            item->data28 = 0;
        }

        item++;
    }
}
