/* @orig func_00182FF0 0x00182FF0 */
#include "ps2types.h"

extern void *heap_alloc(s32 size, s32 flags, s32 align); /* func_00120E60 */
extern void util_mem_set(void *ptr, s32 val, s32 size); /* func_001209B0 */
extern s32 memcard_calc_save_clusters(s32 *data); /* func_001C4BF0 */
extern s32 ui_sprite_slots_init(void); /* func_0019FAB0 */
extern void memcard_init(void); /* func_001C2F70 */

/*
 * func_00182FF0:
 * Initializes and allocates subsystems/structures, sets up table entries,
 * clears specific state arrays and flags, and sets default parameters.
 */
void frontend_sys_init(void) {
    s32 stackData[6];
    s32 i;
    u8 *fe;
    s32 *cfg;

    GP32(0x120C) = 0;
    fe = (u8 *)heap_alloc(0x1040, 2, 0);
    GP32(0x120C) = (u32)fe;

    *(void **)(fe + 0x998) = heap_alloc(0x3c4, 2, 0x40);
    util_mem_set(*(void **)(fe + 0x998), 0, 0x3c4);

    *(u32 *)(fe + 0x988) = 0x16e18;
    *(u32 *)(fe + 0x98c) = 0x16e18;
    *(u32 *)(fe + 0x990) = 0x16e18;

    stackData[0] = 5;
    stackData[1] = 0x3c4;
    stackData[2] = *(s32 *)(fe + 0x988);
    stackData[3] = *(s32 *)(fe + 0x98c);
    stackData[4] = *(s32 *)(fe + 0x990);
    stackData[5] = 0x2544;

    *(s32 *)(fe + 0x9e0) = memcard_calc_save_clusters(stackData);
    ui_sprite_slots_init();

    fe = (u8 *)GP32(0x120C);
    *(u8 *)(fe + 0xfa) = 0;
    *(u8 *)(fe + 0xfb) = 0;
    *(u8 *)(fe + 0xfc) = 0;
    *(u8 *)(fe + 0xfd) = 0;
    *(u8 *)(fe + 0xfe) = 0;
    *(u8 *)(fe + 0xff) = 0;
    *(s32 *)(fe + 0x10) = -1;

    for (i = 0; i < 25; i++) {
        *(s32 *)(fe + 0x164 + i * 4) = 0;
    }

    cfg = (s32 *)GP32(0xAD0);
    cfg[10] = 0;
    cfg[0] = 0;
    cfg[2] = 1;
    cfg[9] = 1;

    GP8(0xAF4) = 1;
    *(u16 *)fe = 100;

    memcard_init();
}
