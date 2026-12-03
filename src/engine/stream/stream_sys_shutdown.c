/* @orig func_00125D70 0x00125D70 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void stream_speech_abort(void); /* func_001259C0 */
extern void stream_voice_release_all_bufs(void); /* func_00124820 */
extern void freelist_pool_destroy(u32 ptr); /* func_00121720 */
extern void stream_slot_close(s32); /* func_00125E30 */

/*
 * Struct representing an entry of size 0xD8 (216 bytes).
 * Offsets accessed: 0x00, 0x04, 0x08, 0x1C, 0x20, 0x24, 0x28.
 */
typedef struct {
    s32 field_00;
    s32 field_04;
    s32 field_08;
    u8 pad_0C[0x10];
    s32 field_1C;
    s32 field_20;
    s32 field_24;
    s32 field_28;
    u8 pad_2C[0xAC];
} Entry_0xD8;

/*
 * Global variables at $gp-relative offsets:
 *   -0x1D14: s32 D_001EF9DC (index)
 *   -0x1D10: Entry_0xD8 D_001EF9E0[] (array of 0xD8-byte entries)
 *   -0x1B58: s32 D_001EFB98 (flag / handle)
 *   -0x1D1B: s8 D_001EF9D5 (busy flag)
 */
extern s32 D_001EF9DC;
extern Entry_0xD8 D_001EF9E0[];
extern s32 D_001EFB98;
extern volatile s8 D_001EF9D5;

/**
 * func_00125D70 - Resets entry fields and waits for busy flag before restoring entry state.
 */
void stream_sys_shutdown(void) {
    s32 saved_val;
    Entry_0xD8 *entry;

    entry = &D_001EF9E0[D_001EF9DC];
    saved_val = entry->field_00;
    entry->field_00 = -1;

    stream_speech_abort();
    stream_voice_release_all_bufs();

    entry->field_04 = 0;
    entry->field_08 = 0;
    entry->field_1C = 0;
    entry->field_20 = 0;
    entry->field_24 = 0;
    entry->field_28 = 0;

    if (D_001EFB98 != 0) {
        freelist_pool_destroy((u32)D_001EFB98);
        D_001EFB98 = 0;
    }

    while (D_001EF9D5 != 0) {
        /* wait for busy flag to clear */
    }

    entry->field_00 = saved_val;
    stream_slot_close(D_001EF9DC);
    entry->field_00 = -1;
}
