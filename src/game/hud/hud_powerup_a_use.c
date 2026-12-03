/* @orig func_001D3570 0x001D3570 */
#include "ps2types.h"

/*
 * Decodes and executes an entry/state update based on table lookup D_001E5068.
 * Accesses an 8-byte entry at offset 0xBB0 + index * 8 in the queue/context struct.
 */

typedef struct QueueEntry {
    u8 type;
    u8 pad[3];
    u32 value;
} QueueEntry;

typedef struct Context {
    u8 pad[0xBB0];
    QueueEntry entries[];
} Context;

extern u8 D_001E5068[];

extern void hud_widget_stop_blink(void *entry); /* func_001D01B0 */
extern void hud_powerup_a_set_blink(void *ctx, s32 index, s32 mode); /* func_001D2380 */
extern void hud_powerup_b_set_blink(u8 *base, s32 index, u8 flag, f32 fval); /* func_001D24A0 */
extern void hud_powerup_b_set_gauge(void *container, s32 index, f32 floatArg); /* func_001D2550 */
extern s32  hud_powerup_b_find_group(void *ctx, s32 type); /* func_001D2970 */
extern u32  hud_powerup_b_append(void *ctx, u32 value, u8 type); /* func_001D29F0 */
extern void hud_powerup_a_remove_and_shift(void *ctx, s32 index); /* func_001D2A90 */
/* NOTE: callee definition has 4 params but really reads only $a0,$a1,$a2 (index in $a2). */
extern void hud_powerup_a_anim_enter(u8 *param_1, u32 value, s32 param_3); /* func_001D2D70 */
extern void hud_powerup_a_to_b_anim(void *ctx, u32 value, s32 index, u32 state); /* func_001D3250 */
extern void hud_powerup_a_to_b_merge_anim(void *ctx, u32 value, s32 index, s32 slot); /* func_001D33E0 */

void hud_powerup_a_use(void *ctx, s32 index)
{
    Context *c = (Context *)ctx;
    QueueEntry *entry = &c->entries[index];
    u8 type = entry->type;
    u32 val = entry->value;
    u8 action = D_001E5068[(u32)type * 0x80];

    if (action == 2) {
        hud_widget_stop_blink(entry);
        /* original: a0=ctx, a1=val, a2=index */
        hud_powerup_a_anim_enter((u8 *)ctx, (u32)val, index);
        hud_powerup_a_remove_and_shift(ctx, index);
    } else if (action == 1 || action == 0) {
        s32 slot = hud_powerup_b_find_group(ctx, (s8)type);
        if (slot == -1) {
            u32 state = hud_powerup_b_append(ctx, val, type);
            hud_powerup_b_set_blink((u8 *)ctx, (s32)state, 1, 1.0f);
            hud_powerup_a_to_b_anim(ctx, val, index, state);
        } else {
            hud_powerup_b_set_gauge(ctx, slot, 1.0f); /* (s8)type also left in $a2; callee ignores it */
            hud_widget_stop_blink(entry);
            hud_powerup_a_to_b_merge_anim(ctx, val, index, slot);
        }
        hud_powerup_a_remove_and_shift(ctx, index);
    } else if (action == 3) {
        hud_powerup_a_set_blink(ctx, index, 4);
    }
}
