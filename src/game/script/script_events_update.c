/* @orig func_00127440 0x00127440 */
#include "ps2types.h"

typedef struct ScriptEventTimer {
    s32 count;      /* remaining triggers (-1 = infinite, 0 = disabled) */
    s32 interval;   /* reload period */
    s32 timer;      /* countdown accumulator */
    s32 cond_code;  /* condition bytecode pointer */
    s32 action_code;/* action bytecode pointer */
} ScriptEventTimer;

extern ScriptEventTimer *D_001F0180;
extern s32 D_001F0184;
extern s32 script_eval(s32 code, s32 a1, s32 a2, s32 a3);

/* Ticks all active race script event timers by dt and evaluates condition/action scripts on expiry. */
void script_events_update(s32 dt) {
    ScriptEventTimer *ev = D_001F0180;
    s32 i;

    for (i = 0; i < D_001F0184; i++, ev++) {
        if (ev->count != 0) {
            ev->timer -= dt;
            if (ev->timer < 0) {
                ev->timer += ev->interval;
                if (script_eval(ev->cond_code, 0, -1, 0) != 0) {
                    script_eval(ev->action_code, 0, -1, 0);
                    if (ev->count > 0) {
                        ev->count--;
                    }
                }
            }
        }
    }
}
