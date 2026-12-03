/* @orig func_00121490 0x00121490 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *heap_sys_alloc(u32 size, u32 align); /* func_001201F0 */
extern void heap_reserve_arena(void); /* func_00120B10 */
extern void cdrom_init(void); /* func_001224D0 */
extern void gs_display_init(void); /* func_00122690 */
extern s32 pad_init(u8 param_1); /* func_00122860 */
extern void math_init_trig_tables(void); /* func_00163F80 */
extern void iop_reboot_and_load_modules(void); /* func_001A7770 */
extern void audio_init(void); /* func_001AB4A0 */
extern s32 memcard_init(void); /* func_001C2F70 */
extern void replay_alloc_buffer(void); /* func_001C86F0 */

/*
 * Global variables / symbols
 */
extern u32 *D_001F21C0;  /* 0x0ad0($gp) */
extern u32 *D_001F21CC;  /* 0x0adc($gp) */
extern u32 *D_001F21C8;  /* 0x0ad8($gp) */
extern u32 *D_001F21C4;  /* 0x0ad4($gp) */
extern u8 D_001F21BE;    /* 0x0ace($gp) */
extern u8 D_00228640;    /* -0x79c0($at), lui 0x23 */
extern u64 D_001E7978;   /* 0x001e7978 */
extern u64 D_001F29B0;   /* 0x12c0($gp) */

/*
 * func_00121490:
 * Initializes memory buffers, sets global flags and tracks, and invokes subsystem initializers.
 */
void engine_init(void) {
    s32 i;
    u32 *ptr;

    D_001F21C0 = (u32 *)heap_sys_alloc(0x54, 0x10);

    /* Zero out 21 (0x15) words: first loop unrolled by 2 until i >= 0xF, then tail loop until i >= 0x11 (17) */
    ptr = D_001F21C0;
    for (i = 0; i < 0xF; i += 2) {
        ptr[i] = 0;
        ptr[i + 1] = 0;
    }
    for (; i < 0x11; i++) {
        ptr[i] = 0;
    }

    D_001F21CC = (u32 *)heap_sys_alloc(0x190, 0x10);
    D_001F21C8 = (u32 *)heap_sys_alloc(0x80, 0x10);
    D_001F21C4 = (u32 *)heap_sys_alloc(0x80, 0x10);

    D_001F21BE = 1;
    D_00228640 = 0;
    D_001F29B0 = D_001E7978;

    replay_alloc_buffer();
    math_init_trig_tables();
    heap_reserve_arena();
    iop_reboot_and_load_modules();
    cdrom_init();
    audio_init();
    pad_init(1);
    memcard_init();
    gs_display_init();
}
