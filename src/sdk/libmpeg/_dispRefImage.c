/* @orig func_001069E8 0x001069E8 */
#include "ps2types.h"

/*
 * func_001069E8 (_dispRefImage)
 *
 * Updates display reference image parameters into the structure pointed to by
 * D_001DB5E4->0x40 using fields from param_1 and a lookup table at D_001DB580,
 * then triggers a display update via func_00106818 if func_00106588 succeeds and param_1->0x28 == 1.
 */

extern void _getPtsDtsFlags(void *a0, void *a1, void *a2, void *a3);
extern s32 _isOutSizeOK(void *a0);
extern void _csc_storeRefImage(void *a0);
extern void _cpr8(void *a0);
extern void _markOutput(void);

extern u8 *D_001DB5E4;
extern u32 D_001DB580[];

void _dispRefImage(u8 *param_1) {
    u8 *ctx = D_001DB5E4;
    u8 *dst = *(u8 **)(ctx + 0x40);
    u64 val;
    u32 table_val;

    _getPtsDtsFlags(param_1, ctx + 0x10, ctx + 0x18, ctx + 0x20);

    ctx = D_001DB5E4;
    val = *(u64 *)(ctx + 0x20);
    *(u32 *)(dst + 0x80) = *(u32 *)(ctx + 0x10);

    table_val = D_001DB580[((s32)(val << 27 >> 32)) & 0xF];
    *(u32 *)(dst + 0xCC) = *(u32 *)(param_1 + 0x5C);
    *(u64 *)(dst + 0x88) = (u64)table_val;

    *(u32 *)(dst + 0xD0) = *(u32 *)(param_1 + 0x60);
    *(u32 *)(dst + 0xB4) = *(u32 *)(param_1 + 0x44);
    *(u32 *)(dst + 0xB8) = *(u32 *)(param_1 + 0x48);
    *(u32 *)(dst + 0xBC) = *(u32 *)(param_1 + 0x4C);
    *(u32 *)(dst + 0xC0) = *(u32 *)(param_1 + 0x50);
    *(u32 *)(dst + 0xC4) = *(u32 *)(param_1 + 0x54);
    *(u32 *)(dst + 0xC8) = *(u32 *)(param_1 + 0x58);

    if (_isOutSizeOK(param_1) != 0 && *(s32 *)(param_1 + 0x28) == 1) {
        if (*(s32 *)(dst + 0xB0) != 0) {
            _csc_storeRefImage(param_1);
        } else {
            _cpr8(param_1);
        }
        _markOutput();
    }
}
