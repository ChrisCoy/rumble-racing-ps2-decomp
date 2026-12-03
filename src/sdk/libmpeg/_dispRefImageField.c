/* @orig func_00106B00 0x00106B00 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 _isOutSizeOK(void *a0);
extern void _cpr8(void *a0);
extern void _markOutput(void);
extern void _getPtsDtsFlags(void *a0, void *a1, void *a2, void *a3);
extern void _csc_storeRefImage(void *a0);

/*
 * Global variables
 * 0x001e0000 - 0x4a1c = 0x001db5e4
 * 0x001e0000 - 0x4854 = 0x001db7ac
 */
extern u8 *D_001DB5E4;
extern s32 D_001DB7AC;

/*
 * _dispRefImageField (0x00106B00)
 *
 * Configures display reference image fields and updates image field state
 * based on current display field settings, then dispatches further rendering.
 */
void _dispRefImageField(u8 *img1, u8 *img2) {
    u8 *primary;
    u8 *secondary;
    u64 flag;
    u8 *ctx;
    u8 *base;

    flag = 0;
    base = D_001DB5E4;
    ctx = *(u8 **)(base + 0x40);

    if (D_001DB7AC == 2) {
        primary = img1;
        secondary = img2;
        flag = 0x40;
    } else {
        primary = img2;
        secondary = img1;
    }

    _getPtsDtsFlags(primary, base + 0x10, base + 0x18, base + 0x20);

    base = D_001DB5E4;
    *(u64 *)(ctx + 0x88) = 1;
    *(u32 *)(ctx + 0x80) = *(u32 *)(base + 0x10);

    _getPtsDtsFlags(secondary, base + 0x28, base + 0x30, base + 0x38);

    base = D_001DB5E4;
    *(u64 *)(ctx + 0x88) = 1;
    *(u32 *)(ctx + 0x80) = *(u32 *)(base + 0x28);

    *(u64 *)(base + 0x20) |= flag;
    *(u64 *)(base + 0x38) |= flag;

    *(u32 *)(ctx + 0xcc) = *(u32 *)(primary + 0x5c);
    *(u32 *)(ctx + 0xd0) = *(u32 *)(primary + 0x60);
    *(u32 *)(ctx + 0xb4) = *(u32 *)(primary + 0x44);
    *(u32 *)(ctx + 0xb8) = *(u32 *)(secondary + 0x48);
    *(u32 *)(ctx + 0xc0) = *(u32 *)(primary + 0x50);
    *(u32 *)(ctx + 0xc4) = *(u32 *)(secondary + 0x54);

    if (_isOutSizeOK(img1) != 0) {
        if (*(s32 *)(img1 + 0x28) == 1 && *(s32 *)(img2 + 0x28) == 1) {
            *(s32 *)(img1 + 0x10) <<= 1;

            if (*(s32 *)(ctx + 0xb0) != 0) {
                _csc_storeRefImage(img1);
            } else {
                _cpr8(img1);
            }

            *(s32 *)(img1 + 0x10) >>= 1;
            _markOutput();
        }
    }
}
