/* @orig func_0010AB00 0x0010AB00 */
#include "ps2types.h"

/* Forward declarations of callees */
extern void FlushCache(s32);
extern s32 sceDeci2Open(s32, void *, void *);
extern s32 sceTty_ring_init(s32);

/* Global data / addresses */
extern s32 D_001F7110;
extern u32 D_001F7114;
extern u32 D_001F7118;
extern u32 D_001F711C;
extern void *D_001F7120;
extern void *D_001F7124;
extern s32 D_001F7128;

extern u8 D_0010A748[];
extern u8 D_001F7140[];
extern u8 D_001F7280[];

/**
 * sceTtyInit - Initializes the TTY system / buffer descriptors.
 *
 * Flushes cache, invokes an initialization helper, and configures the TTY
 * control structure and uncached buffer pointers if successful.
 */
s32 sceTtyInit(void) {
    FlushCache(0);

    D_001F7110 = sceDeci2Open(0x210, &D_001F7110, D_0010A748);
    if (D_001F7110 < 0) {
        return 0;
    }

    D_001F711C = 0;
    D_001F7114 = 0;
    D_001F7118 = 0;

    /* 0x20000000 bit set represents uncached kseg1 access */
    D_001F7124 = (void *)((u32)D_001F7280 | 0x20000000);
    D_001F7120 = (void *)((u32)D_001F7140 | 0x20000000);

    *(u16 *)((u8 *)D_001F7120 + 4) = 0x210;
    *(u8 *)((u8 *)D_001F7120 + 6) = 0x45;
    *(u8 *)((u8 *)D_001F7120 + 7) = 0x48;
    *(u32 *)((u8 *)D_001F7120 + 8) = 0;
    *(u16 *)((u8 *)D_001F7120 + 2) = 0;

    D_001F7128 = sceTty_ring_init(0x100);

    return 1;
}
