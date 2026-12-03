/* @orig func_0015DBA0 0x0015DBA0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void cam_rig_reset(s32 arg0, s32 arg1);
extern void cam_rig_bind_target(s32 index, u8 *target);
extern void cam_director_select_slot(s32 arg0, s32 arg1);
extern s32 cam_director_find_best_zone(s32 index, void *item);

/*
 * Global variables at specific gp-relative offsets
 */
extern s32 D_001F1BC8[]; /* gp + 0x4d8 */
extern u8  D_001F1BE0[]; /* gp + 0x4f0 */
extern u8  D_001F1C40[]; /* gp + 0x550 */
extern u8  D_001F1CA0[]; /* gp + 0x5b0 */
extern s32 D_001F1CC8[]; /* gp + 0x5d8 */
extern s32 D_001F20B8;   /* gp + 0x9c8 */

struct ItemData {
    s32 values[11];
    s32 index;
};

struct EntryData {
    s32 unk0;
    s32 param;
    s32 unk8;
    s32 unkC;
    s32 unk10;
};

/*
 * func_0015DBA0
 * Updates an array entry and iterates over items based on conditions,
 * updating or dispatching events/callbacks.
 */
void cam_director_set_replay_mode(s32 index, s32 flag)
{
    s32 i;

    D_001F1BC8[index] = flag;

    if (flag != 0) {
        struct ItemData *item = (struct ItemData *)D_001F1BE0;
        struct EntryData *entry = (struct EntryData *)D_001F1CA0;
        s32 *state = D_001F1CC8;

        for (i = 0; i < D_001F20B8; i++) {
            cam_director_find_best_zone(i, (void *)entry->param);
            /* The original tests $v0 after this call, but func_0015DDD0 always returns
             * with $v0 = 0 (0x15DE7C), so the "found" branch is dead:
             *     if (*state != 0) func_00158220(i, (u8 *)*state);
             *     else func_00157B00(item->values[item->index], i);
             */
            if (*state == 0) {
                cam_director_select_slot(i, 2);
            }
            item++;
            entry++;
            state++;
        }
    } else {
        struct ItemData *item = (struct ItemData *)D_001F1C40;

        for (i = 0; i < D_001F20B8; i++) {
            cam_rig_reset(item->values[item->index], i);
            item++;
        }
    }
}
