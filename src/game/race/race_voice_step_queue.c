/* @orig func_00164C20 0x00164C20 */
#include "ps2types.h"

extern u8 D_00000ACE;   /* frontend active flag ($gp+0xACE) */
extern s32 D_00000A6C;  /* next voice queue index */
extern u8 D_00000A80;   /* voice queue entry count */
extern u8 D_00000A70[]; /* sorted voice queue indices */
extern u8 D_00000A86[]; /* voice queue slot IDs (stride 8) */
extern void race_voice_trigger_slot(u32 slot_id, u32 is_last);

/* Triggers the next queued race announcer voice slot if in race mode and entries remain. */
s32 race_voice_step_queue(void) {
    if (D_00000ACE == 0) {
        s32 index = D_00000A6C;
        u32 limit = D_00000A80;
        if (index < (s32)limit) {
            u8 sorted_idx = D_00000A70[index];
            u8 slot_id = D_00000A86[(u32)sorted_idx * 8];
            u32 is_last = (index == (s32)(limit - 1));
            race_voice_trigger_slot(slot_id, is_last);
            return 1;
        }
    }
    return 0;
}
