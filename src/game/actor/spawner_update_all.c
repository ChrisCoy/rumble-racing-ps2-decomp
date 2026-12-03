/* @orig func_001279B0 0x001279B0 */
#include "ps2types.h"

/*
 * func_001279B0
 *
 * Iterates through an array of objects referenced by D_001F0188 (pointed to by gp - 0x1568).
 * For each object, inspects flags/counters in its secondary struct, invokes func_00127770,
 * masks the status field, and decrements a timer by the passed step amount (param_1).
 * Triggers func_00127770 again if the timer underflows, adding the period/interval.
 */

/* Callee declarations */
extern void spawner_trigger_spawn(void *obj, ...);

/* Global list pointer */
extern void **D_001F0188;

struct SubObject {
    u8 pad00[0xc];
    s32 interval;     /* 0x0c */
    s32 timer;        /* 0x10 */
    s16 limit;        /* 0x14 */
    s16 flags;        /* 0x16 */
    s16 active;       /* 0x18 */
    s16 counter;      /* 0x1a */
};

struct Object {
    u8 pad00[0x4];
    struct SubObject *sub; /* 0x04 */
};

void spawner_update_all(s16 delta) {
    void **list_head = D_001F0188;
    s32 count = *(s32 *)list_head;
    struct Object **cur = (struct Object **)(list_head + 1);

    for (; count > 0; count--, cur++) {
        struct Object *obj = *cur;
        struct SubObject *sub = obj->sub;

        s32 count1 = (sub->flags >> 8) & 0xf;
        if (count1 > 0) {
            do {
                spawner_trigger_spawn(obj, 1);
                count1--;
            } while (count1 > 0);
        }

        s32 count2 = (sub->flags >> 12) & 0xf;
        if (count2 > 0) {
            do {
                spawner_trigger_spawn(obj);
                count2--;
            } while (count2 > 0);
        }

        sub->flags = (u8)sub->flags;

        if (sub->counter < sub->limit) {
            if (sub->active != 0 && (sub->flags & 1) == 0) {
                s32 new_timer = (s16)(sub->timer - delta);
                sub->timer = new_timer;
                if (new_timer < 0) {
                    sub->timer = new_timer + sub->interval;
                    spawner_trigger_spawn(obj, 1);
                }
            }
        }
    }
}
