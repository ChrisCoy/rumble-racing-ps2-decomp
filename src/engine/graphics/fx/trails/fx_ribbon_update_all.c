#include "ps2types.h"

struct FxRibbonMgr {
    u32 pool;
    u32 cur_idx;
    u8 *cur_buf;
    u32 count;
};

struct FxRibbon {
    u8 pad0[0x2c0];
    struct FxRibbon *next;  /* 0x2c0 */
    u8 tail;                /* 0x2c4 */
    u8 head;                /* 0x2c5 */
    u8 count;               /* 0x2c6 */
    u8 pad2c7;              /* 0x2c7 */
    s32 last_frame;         /* 0x2c8 */
    s32 total_time_bits;    /* 0x2cc */
};

extern struct FxRibbonMgr *D_001ED8E8;
extern void fx_ribbon_push_point(u8 *ribbon, u8 *parent_obj, f32 dt); /* func_001BE550 */

/*
 * fx_ribbon_update_all (@orig func_001BE660)
 *
 * Advances the active ribbon list for the current double buffer by
 * dt = ticks * (1/1200). Resets any ribbon that skipped a frame or when the
 * buffer's cut/reset flag (+0x57E48) was set by cam_rig_reset.
 */
void fx_ribbon_update_all(s32 parent_obj, s32 ticks)
{
    f32 dt;
    u8 *buf;
    s32 frame;
    u8 reset_flag;
    s32 prev_frame;
    struct FxRibbon *curr;

    dt = ((f32)ticks) * 0.00083333335f;

    buf = D_001ED8E8->cur_buf;

    frame = *(s32 *)(buf + 0x57e44) + 1;
    *(s32 *)(buf + 0x57e44) = frame;

    reset_flag = *(u8 *)(buf + 0x57e48);
    *(u8 *)(buf + 0x57e48) = 0;

    if (D_001ED8E8->count != 0) {
        prev_frame = frame - 1;
        curr = *(struct FxRibbon **)(buf + 0x57e40);

        while (curr != NULL) {
            if (curr->last_frame != prev_frame || reset_flag != 0) {
                curr->tail = 0;
                curr->head = 1;
                curr->count = 0;
                curr->total_time_bits = 0;
                curr->last_frame = 0;
            }

            curr->last_frame = *(s32 *)(buf + 0x57e44);
            fx_ribbon_push_point((u8 *)curr, (u8 *)parent_obj, dt);
            curr = curr->next;
        }
    }
}
