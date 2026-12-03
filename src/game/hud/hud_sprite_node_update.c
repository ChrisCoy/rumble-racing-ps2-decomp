/* @orig func_001D5E30 0x001D5E30 */
#include "ps2types.h"

/* Callee declarations */
extern s32 hud_tween_ring_count(void *ptr);
extern s32 hud_dial_update_anim(void *ptr, f32 param, void *param_3);
extern void hud_dial_set_pos(void *ptr, f32 a, f32 b);
extern void hud_tween_ring_pop(void *state);
extern s32 hud_sprite_step_tween(f32 dt, void *p2, void *p3, void *p4, void *p5, s32 p6, void *out_x, void *out_y);

/*
 * func_001D5E30:
 * Processes object physics/collision state updates using sub-structures at
 * offsets 0x60, 0x11e4, 0x11f0, 0x1830, and 0x1834.
 */
u32 hud_sprite_node_update(void *arg0, u8 *obj, void *arg2, void *arg3, f32 f12) {
    s32 index;
    u8 code;
    u8 status;
    f32 val1;
    f32 val2;
    void *item;

    index = *(s32 *)(obj + 0x11E4);
    item = (void *)(obj + (index * 0xE0) + 0x60);

    code = (u8)hud_dial_update_anim(obj + 0x11F0, f12, arg2);

    /* a0=arg0, a1=obj, a2=item, a3=arg2, t0=code, t1/t2 = out pointers */
    status = (u8)hud_sprite_step_tween(f12, arg0, obj, item, arg2, (s32)code, obj + 0x1830, obj + 0x1834);

    val1 = *(f32 *)(obj + 0x1830);
    val2 = *(f32 *)(obj + 0x1834);

    hud_dial_set_pos(obj + 0x11F0, val1, val2);

    if (status == 2) {
        return 0;
    }
    if (status == 1) {
        if (hud_tween_ring_count(obj + 0x60) >= 2) {
            hud_tween_ring_pop(obj + 0x60);
        }
        return 0;
    }
    if (status == 0) {
        return 1;
    }
    /* other codes: original returns the caller's untouched $s0 */
    return 0;
}
