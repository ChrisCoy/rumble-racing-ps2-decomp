/* @orig func_001BD6A0 0x001BD6A0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 actor_base_dispatch(u32 a0, void *a1, u32 a2, u32 a3); /* func_0016D0A0 */
extern u32 actor_trigger_init(void *a0, u32 a1, u32 a2); /* func_001BD3C0 */
extern void actor_trigger_handle_inbox(void *a0); /* func_001BD470 */
extern u32 actor_trigger_on_enter(void *a0, u32 a1); /* func_001BD580 */
extern u32 actor_trigger_match_filter(u32 a0, s16 a1, const u8 *a2); /* func_001BD620 */

/*
 * Dispatches an action / message based on (cmd & 0xFF) for an object.
 *
 * Cases (jump table at 0x001F94C0):
 *   1: returns 0x100
 *   2: calls func_001BD3C0(obj, arg2, arg3)
 *   3, 4, 5, 9: returns 0
 *   6: if flag at +0xB8 set, calls func_001BD470(obj); then decrements countdown timer at +0xF0 by arg2
 *   7: if countdown <= 0 and flag & 0x10 at +0xEC is clear, calls func_001BD620(obj->0xED, obj->0xEE)
 *   8: calls func_001BD580(obj, arg2)
 *   default: delegates to func_0016D0A0(cmd, obj, arg2)
 */
u32 actor_trigger_dispatch(u32 cmd, u8 *obj, s32 step, u32 extra) {
    u32 result;

    switch ((u8)cmd) {
    case 1:
        result = 0x100;
        break;

    case 2:
        result = actor_trigger_init(obj, step, extra);
        break;

    case 3:
    case 4:
    case 5:
    case 9:
        result = 0;
        break;

    case 6:
        if (obj[0xB8] != 0) {
            actor_trigger_handle_inbox(obj);
        }
        if (*(s32 *)(obj + 0xF0) > 0) {
            *(s32 *)(obj + 0xF0) -= step;
            if (*(s32 *)(obj + 0xF0) < 0) {
                *(s32 *)(obj + 0xF0) = 0;
            }
        }
        result = 0;
        break;

    case 7:
        if (*(s32 *)(obj + 0xF0) <= 0) {
            if ((obj[0xEC] & 0x10) == 0) {
                result = (u8)actor_trigger_match_filter(obj[0xED], *(s16 *)(obj + 0xEE), (const u8 *)step);   /* entry $a2 untouched on this path */
                break;
            }
        }
        result = 0;
        break;

    case 8:
        result = actor_trigger_on_enter(obj, step);
        break;

    default:
        result = actor_base_dispatch(cmd, obj, step, extra);   /* entry $a3 untouched */
        break;
    }

    return result;
}
