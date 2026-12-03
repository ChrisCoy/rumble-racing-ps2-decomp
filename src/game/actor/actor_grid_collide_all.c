/* @orig func_0016D710 0x0016D710 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void actor_grid_collide_bucket(s32 arg0);
extern void actor_grid_collide_lists(s32 arg0, s32 arg1);

/*
 * Global variables at $gp offsets 0xf0c and 0xf10
 * Ghidra identifies them at 0x001F25FC and 0x001F2600.
 */
extern s32 D_001F25FC;
extern s32 *D_001F2600;

/*
 * Iterates over an array of pointers/IDs, processing each element with
 * func_0016D7C0, and pairs of consecutive elements with func_0016D8D0,
 * closing the loop by pairing the last element with the first element.
 */
void actor_grid_collide_all(void)
{
    s32 count;
    s32 *ptr;
    s32 current;
    s32 next;

    ptr = D_001F2600;
    count = D_001F25FC - 1;
    current = *ptr;

    if (count > 0) {
        do {
            if (current != 0) {
                next = ptr[1];
                actor_grid_collide_bucket(current);
                if (next != 0) {
                    actor_grid_collide_lists(current, next);
                }
            }
            count--;
            ptr++;
            current = *ptr;
        } while (count > 0);
    }

    if (current != 0) {
        next = *D_001F2600;
        actor_grid_collide_bucket(current);
        if (next != 0) {
            actor_grid_collide_lists(current, next);
        }
    }
}
