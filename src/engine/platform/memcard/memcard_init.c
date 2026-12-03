/* @orig func_001C2F70 0x001C2F70 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void memcard_shutdown(void);
extern s32 sceMcInit(void);
extern void memcard_request_rescan(void);

/*
 * Struct for entries at D_00245C88 (size 0x14 = 20 bytes)
 */
struct ItemEntry {
    u8 field_00;
    u8 field_01;
    u8 pad_02[2];
    s32 outer_idx; // offset 0x04 ($v1)
    s32 inner_idx; // offset 0x08 ($v0)
    s32 field_0c;  // offset 0x0c
    s32 field_10;  // offset 0x10
};

/*
 * External data references
 */
extern u32 D_00245410;
extern u32 D_00245430;
extern u8 D_00245434;
extern struct ItemEntry D_00245C88[2][1];
extern s32 D_000034A8; // accessed via $gp + 0x34a8

/*
 * func_001C2F70
 *
 * Calls initialization routines; if func_00112630 returns 0,
 * clears flags at 0x00245410/30/34, invokes func_001C4C80,
 * initializes a 2x1 array of ItemEntry structures at 0x00245C88,
 * sets a global flag, and returns the result of func_00112630.
 */
s32 memcard_init(void) {
    s32 status;
    s32 i;
    s32 j;
    struct ItemEntry *entry;

    memcard_shutdown();
    status = sceMcInit();

    if (status == 0) {
        D_00245410 = 0;
        D_00245430 = 0;
        D_00245434 = 0;
        memcard_request_rescan();

        entry = &D_00245C88[0][0];
        for (i = 0; i < 2; i++) {
            for (j = 0; j <= 0; j++) {
                entry->field_00 = 0;
                entry->field_01 = 0;
                entry->field_10 = 0;
                entry->field_0c = 0;
                entry->outer_idx = i;
                entry->inner_idx = j;
                entry++;
            }
        }

        D_000034A8 = 1;
    }

    return status;
}
